package org.mavlink.qgroundcontrol;

import android.content.Context;
import android.security.keystore.KeyGenParameterSpec;
import android.security.keystore.KeyPermanentlyInvalidatedException;
import android.security.keystore.KeyProperties;

import java.io.DataInputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.security.GeneralSecurityException;
import java.security.Key;
import java.security.KeyStore;
import java.security.KeyStoreException;
import java.security.ProviderException;
import java.util.Arrays;
import java.util.regex.Pattern;

import javax.crypto.AEADBadTagException;
import javax.crypto.Cipher;
import javax.crypto.KeyGenerator;
import javax.crypto.SecretKey;
import javax.crypto.spec.GCMParameterSpec;

/**
 * Dhh: secrets (the AI API keys) for src/DhhSecrets/AndroidKeystoreBackend. Each secret is sealed with AES-256-GCM
 * under one key held in the Android Keystore and kept as one file in the app's no-backup directory:
 * a version byte, the 12-byte IV, then the ciphertext and 16-byte tag. The secret's name is the associated data.
 * Called from C++ on the Qt thread. Never logs a secret's value.
 */
public class DhhSecretStore {
    private static final String TAG = "DhhSecretStore";

    /** Results; mirrored in AndroidKeystoreBackend.cc. 0 is unused so a failed JNI call never reads as OK */
    public static final int STATUS_OK = 1;
    public static final int STATUS_NOT_FOUND = 2;    // No such secret, or it could no longer be decrypted
    public static final int STATUS_UNAVAILABLE = 3;  // The Keystore failed
    public static final int STATUS_ERROR = 4;        // Bad name, or a file could not be read or written

    private static final String KEYSTORE_PROVIDER = "AndroidKeyStore";
    private static final String KEY_ALIAS = "dhh_secret_store_v1";
    private static final String TRANSFORMATION = "AES/GCM/NoPadding";
    private static final String DIRECTORY = "dhh_secrets";
    private static final String TEMP_SUFFIX = ".tmp";  // Never a valid name, which has no dot
    private static final byte FILE_VERSION = 1;
    private static final int IV_BYTES = 12;
    private static final int TAG_BITS = 128;
    private static final int HEADER_BYTES = 1 + IV_BYTES;
    private static final int MAX_FILE_BYTES = 64 * 1024;
    private static final Pattern NAME = Pattern.compile("[A-Za-z0-9_]{1,64}");

    private static final Object lock = new Object();

    /** True when the Keystore key exists or could be created */
    public static boolean isAvailable(final Context context) {
        synchronized (lock) {
            try {
                getOrCreateKey(loadKeyStore());
                return true;
            } catch (final Exception e) {
                failed("isAvailable", STATUS_UNAVAILABLE, e);
                return false;
            }
        }
    }

    /**
     * Reads a secret into out[0], which is set to null unless the result is STATUS_OK.
     * A file that provably can never be decrypted (the key is absent or permanently invalidated, or the tag does
     * not match) is deleted and reads as STATUS_NOT_FOUND, so the user enters the secret again. Any other Keystore
     * failure reads as STATUS_UNAVAILABLE and deletes nothing.
     */
    public static int read(final Context context, final String name, final String[] out) {
        synchronized (lock) {
            try {
                if (out == null || out.length < 1) {
                    return STATUS_ERROR;
                }
                out[0] = null;
                if (!isValidName(name)) {
                    return STATUS_ERROR;
                }

                final File file = new File(directory(context), name);
                if (!file.isFile()) {
                    return STATUS_NOT_FOUND;
                }

                final KeyStore keyStore;
                try {
                    keyStore = loadKeyStore();
                } catch (final GeneralSecurityException | IOException | ProviderException e) {
                    return failed("read", STATUS_UNAVAILABLE, e);
                }

                final byte[] data;
                try {
                    data = readFile(file);
                } catch (final IOException e) {
                    return failed("read", STATUS_ERROR, e);
                }

                if (data == null || data[0] != FILE_VERSION) {
                    // Not a file this version wrote; kept, and replaced by the next write
                    return failed("read", STATUS_ERROR, null);
                }

                // Deletes only on proof the file can never be decrypted: the key is absent or permanently
                // invalidated, or the tag does not match. Any other Keystore failure may be transient (keystore2),
                // and the key is shared by every secret, so it deletes nothing.
                try {
                    final SecretKey key = existingKey(keyStore);
                    if (key == null) {
                        if (keyStore.containsAlias(KEY_ALIAS)) {
                            return failed("read", STATUS_UNAVAILABLE, null);
                        }
                        return discard(file, null);
                    }
                    final Cipher cipher = Cipher.getInstance(TRANSFORMATION);
                    cipher.init(Cipher.DECRYPT_MODE, key, new GCMParameterSpec(TAG_BITS, data, 1, IV_BYTES));
                    cipher.updateAAD(associatedData(name));
                    final byte[] plain = cipher.doFinal(data, HEADER_BYTES, data.length - HEADER_BYTES);
                    out[0] = new String(plain, StandardCharsets.UTF_8);
                    Arrays.fill(plain, (byte) 0);
                    return STATUS_OK;
                } catch (final KeyPermanentlyInvalidatedException e) {
                    // The key can never be used again; the next write creates a new one
                    deleteKey(keyStore);
                    return discard(file, e);
                } catch (final AEADBadTagException e) {
                    return discard(file, e);
                } catch (final GeneralSecurityException | ProviderException e) {
                    // Includes UnrecoverableKeyException, which does not prove the key is gone
                    return failed("read", STATUS_UNAVAILABLE, e);
                }
            } catch (final Exception e) {
                if (out != null && out.length > 0) {
                    out[0] = null;
                }
                return failed("read", STATUS_ERROR, e);
            }
        }
    }

    /** Seals a secret and replaces its file atomically */
    public static int write(final Context context, final String name, final String value) {
        synchronized (lock) {
            try {
                if (!isValidName(name) || value == null) {
                    return STATUS_ERROR;
                }

                final byte[] plain = value.getBytes(StandardCharsets.UTF_8);
                final byte[] data;
                try {
                    final Cipher cipher = encryptCipher(loadKeyStore(), name);
                    final byte[] iv = cipher.getIV();  // Generated by the Keystore, never supplied
                    if (iv == null || iv.length != IV_BYTES) {
                        return failed("write", STATUS_ERROR, null);
                    }
                    final byte[] sealed = cipher.doFinal(plain);
                    data = new byte[HEADER_BYTES + sealed.length];
                    data[0] = FILE_VERSION;
                    System.arraycopy(iv, 0, data, 1, IV_BYTES);
                    System.arraycopy(sealed, 0, data, HEADER_BYTES, sealed.length);
                } catch (final GeneralSecurityException | IOException | ProviderException e) {
                    return failed("write", STATUS_UNAVAILABLE, e);
                } finally {
                    Arrays.fill(plain, (byte) 0);
                }

                try {
                    writeAtomically(directory(context), name, data);
                } catch (final IOException e) {
                    return failed("write", STATUS_ERROR, e);
                }
                return STATUS_OK;
            } catch (final Exception e) {
                return failed("write", STATUS_ERROR, e);
            }
        }
    }

    /** Deletes a secret's file */
    public static int remove(final Context context, final String name) {
        synchronized (lock) {
            try {
                if (!isValidName(name)) {
                    return STATUS_ERROR;
                }
                final File file = new File(directory(context), name);
                if (!file.exists()) {
                    return STATUS_NOT_FOUND;
                }
                return file.delete() ? STATUS_OK : failed("remove", STATUS_ERROR, null);
            } catch (final Exception e) {
                return failed("remove", STATUS_ERROR, e);
            }
        }
    }

    private static boolean isValidName(final String name) {
        return name != null && NAME.matcher(name).matches();
    }

    private static File directory(final Context context) {
        return new File(context.getNoBackupFilesDir(), DIRECTORY);
    }

    private static byte[] associatedData(final String name) {
        return name.getBytes(StandardCharsets.UTF_8);
    }

    private static KeyStore loadKeyStore() throws GeneralSecurityException, IOException {
        final KeyStore keyStore = KeyStore.getInstance(KEYSTORE_PROVIDER);
        keyStore.load(null);
        return keyStore;
    }

    private static SecretKey existingKey(final KeyStore keyStore) throws GeneralSecurityException {
        final Key key = keyStore.getKey(KEY_ALIAS, null);
        return (key instanceof SecretKey) ? (SecretKey) key : null;
    }

    private static SecretKey getOrCreateKey(final KeyStore keyStore) throws GeneralSecurityException {
        final SecretKey existing = existingKey(keyStore);
        if (existing != null) {
            return existing;
        }
        if (keyStore.containsAlias(KEY_ALIAS)) {
            // Present but not usable as a secret key: never overwrite it
            throw new KeyStoreException("Keystore entry is not a secret key");
        }

        final KeyGenerator generator = KeyGenerator.getInstance(KeyProperties.KEY_ALGORITHM_AES, KEYSTORE_PROVIDER);
        generator.init(new KeyGenParameterSpec.Builder(KEY_ALIAS,
                KeyProperties.PURPOSE_ENCRYPT | KeyProperties.PURPOSE_DECRYPT)
                .setBlockModes(KeyProperties.BLOCK_MODE_GCM)
                .setEncryptionPaddings(KeyProperties.ENCRYPTION_PADDING_NONE)
                .setKeySize(256)
                .setRandomizedEncryptionRequired(true)
                .setUserAuthenticationRequired(false)
                .build());
        return generator.generateKey();
    }

    private static Cipher encryptCipher(final KeyStore keyStore, final String name) throws GeneralSecurityException {
        final Cipher cipher = Cipher.getInstance(TRANSFORMATION);
        try {
            cipher.init(Cipher.ENCRYPT_MODE, getOrCreateKey(keyStore));
        } catch (final KeyPermanentlyInvalidatedException e) {
            // Replace a key that can never be used again; files sealed with it are discarded when read.
            // UnrecoverableKeyException may be transient and propagates (STATUS_UNAVAILABLE): the key is kept.
            QGCLogger.w(TAG, "Replacing the Keystore key: " + e.getClass().getName());
            keyStore.deleteEntry(KEY_ALIAS);
            cipher.init(Cipher.ENCRYPT_MODE, getOrCreateKey(keyStore));
        }
        cipher.updateAAD(associatedData(name));
        return cipher;
    }

    private static void deleteKey(final KeyStore keyStore) {
        try {
            keyStore.deleteEntry(KEY_ALIAS);
        } catch (final Exception e) {
            QGCLogger.w(TAG, "Failed to delete the Keystore key: " + e.getClass().getName());
        }
    }

    /** The file's bytes, or null when its size cannot be that of a sealed secret */
    private static byte[] readFile(final File file) throws IOException {
        final long length = file.length();
        if (length < HEADER_BYTES + TAG_BITS / 8 || length > MAX_FILE_BYTES) {
            return null;
        }
        final byte[] data = new byte[(int) length];
        try (DataInputStream in = new DataInputStream(new FileInputStream(file))) {
            in.readFully(data);
        }
        return data;
    }

    private static void writeAtomically(final File directory, final String name, final byte[] data)
            throws IOException {
        if (!directory.isDirectory() && !directory.mkdirs()) {
            throw new IOException("Cannot create the secrets directory");
        }

        final File target = new File(directory, name);
        final File temp = new File(directory, name + TEMP_SUFFIX);
        boolean replaced = false;
        try {
            try (FileOutputStream out = new FileOutputStream(temp)) {
                out.write(data);
                out.getFD().sync();
            }
            if (!temp.renameTo(target)) {
                throw new IOException("Cannot replace the secret file");
            }
            replaced = true;
        } finally {
            if (!replaced && temp.exists() && !temp.delete()) {
                QGCLogger.w(TAG, "Failed to delete a temporary secret file");
            }
        }
    }

    /** Deletes a file that can no longer be decrypted */
    private static int discard(final File file, final Exception e) {
        QGCLogger.w(TAG, "Discarding a secret that cannot be decrypted"
                + ((e != null) ? ": " + e.getClass().getName() : ""));
        if (!file.delete()) {
            QGCLogger.w(TAG, "Failed to delete an undecryptable secret file");
        }
        return STATUS_NOT_FOUND;
    }

    private static int failed(final String operation, final int status, final Exception e) {
        QGCLogger.w(TAG, operation + " failed with status " + status
                + ((e != null) ? ": " + e.getClass().getName() : ""));
        return status;
    }
}
