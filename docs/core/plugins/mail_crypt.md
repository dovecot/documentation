---
layout: doc
title: mail-crypt
dovecotlinks:
  mail_crypt:
    hash: mail-crypt-plugin-mail-crypt
    text: "Mail Crypt Plugin: mail-crypt"
  mail_crypt_settings:
    hash: settings
    text: "Mail Crypt Plugin: Settings"
  mail_crypt_fs_crypt:
    hash: fs-crypt
    text: "Mail Crypt Plugin: fs-crypt"
  mail_crypt_global_keys:
    hash: global-keys
    text: "Mail Crypt Plugin: Global Keys"
  mail_crypt_folder_keys:
    hash: folder-keys
    text: "Mail Crypt Plugin: Folder Keys"
  mail_crypt_ec_key:
    hash: elliptic-curve-ec-key
    text: "Mail Crypt Plugin: Elliptic Curve (EC) Keys"
  mail_crypt_supported_sym_algorithms:
    hash: supported-symmetric-algorithms
    text: "Mail Crypt Plugin: Supported symmetric algorithms"
  mail_crypt_converting_ec_key_to_pkey:
    hash: converting-ec-key-to-pkey
    text: "Mail Crypt Plugin: Converting EC key to PKEY"
---

<script setup>
import DoveadmComponent from '@components/DoveadmComponent.vue'
import SettingsComponent from '@components/SettingsComponent.vue'
</script>

# Mail Crypt Plugin (`mail-crypt`)

The mail crypt plugin is used to secure email messages stored in a Dovecot
system. Messages are encrypted before written to storage and decrypted after
reading. Both operations are transparent to the user.

In case of unauthorized access to the storage backend, the messages will,
without access to the decryption keys, be unreadable to the offending party.

There can be a single encryption key for the whole system or each user can have
a key of their own. The used cryptographical methods are widely used standards
and keys are stored in portable formats, when possible.

## Functional Overview

The use of mail crypt plugin depends on a user having a keypair, a private and
a public key, for asymmetric cryptography. These keys are provisioned in a
variable via the user database or directly from Dovecot configuration files.

The public half of the provisioned keypairs are used to generate and encrypt
keys for symmetric encryption. The symmetric keys are used to encrypt and
decrypt individual files. Symmetric encryption is faster and more suitable for
block mode storage encryption. The symmetric key used to encrypt a file is
stored, after being encrypted with the public asymmetric key, together with the
file.

## Encryption Technologies

The mail crypt plugin provides encryption at rest for emails.

Encryption of the messages is performed using the symmetric Advanced
Encryption Standard (AES) algorithm in Galois/Counter Mode (GCM) with 256 bit
keys. Integrity of the data is ensured using Authenticated Encryption with
Associated Data (AEAD) with SHA256 hashing.

The encryption keys for the symmetric encryption are randomly
generated. These keys in turn are encrypted using a key derived with from the
provisioned private key.

Provisioned keys can be Elliptic Curve (EC) keys or RSA keys.
[[changed,mail_crypt_ml_kem_keys]] ML-KEM keys are also
supported with OpenSSL 3.3+. Encryption is done using the Integrated
Encryption Scheme (IES). This algorithm is usable both with EC and RSA keys.

## Limitations

By default, AES-GCM is used. This algorithm is limited to 64 GiB input, after
potential compression. If you expect to run to this limitation, you should use
AES-CBC or ChaCha20-Poly1305 algorithm.

Also, particularly the AES-XTS or AES-CCM cannot be used due to the way they work. 

## Technical Requirements

Using per-folder keys is not considered production quality, but global keys
are fine.

::: warning
Improper configuration or use can make your emails unrecoverable! Treat
encryption with care and backup encryption keys!
:::

This page assumes you are using configuring mail encryption from scratch with
a recent version of Dovecot.

### Supported symmetric algorithms

While mail crypt plugin does not support setting encryption algorithm,
it is possible to specify one with FS crypt.

Dovecot supports all algorithms in OpenSSL that have an OID assigned,
and additionally few more (with official OIDs).

In particular, XTS, CCM and CTR modes are not supported, due to the way
they would need to be handled. Some operating systems limit the available
algorithms with policies.

It is recommended to use AES-GCM or ChaCha20-Poly1305 algorithm, with SHA256 or greater.

Algorithm setting format is &lt;algorithm name&gt;&dash;&lt;mode&gt;&dash;&lt;hash algorithm;&gt;.
E.g. `aes-256-gcm-sha256` or `chacha20-poly1305-sha256`.

Note that hash algorithm is used for various hashing purposes, not just data integrity, so it
is always required.

Files encrypted with one algorithm can be decrypted even if the configuration specifies different algorithm,
as the parameters are stored in the file.

List of known algorithms that Dovecot supports as of writing.

| Encryption algorithm | Supported size | Supported modes |
| -------------------- | -------------- | --------------- |
| [chacha20](https://en.wikipedia.org/wiki/ChaCha20) | - | [poly1305](https://en.wikipedia.org/wiki/ChaCha20-Poly1305)<sup>1,3</sup> |
| [aes](https://en.wikipedia.org/wiki/Advanced_Encryption_Standard) | 128, 192, 256 | [gcm](https://en.wikipedia.org/wiki/Galois/Counter_Mode)<sup>1</sup>, [cbc](https://en.wikipedia.org/wiki/Block_cipher_mode_of_operation#CBC)<sup>2</sup> |
| [camellia](https://en.wikipedia.org/wiki/Camellia_&#40;cipher&#41;) | 128, 192, 256 | [cbc](https://en.wikipedia.org/wiki/Block_cipher_mode_of_operation#CBC)<sup>2</sup> |
| [aria](https://en.wikipedia.org/wiki/ARIA_&#40;cipher&#41;) | 128, 192, 256 | [cbc](https://en.wikipedia.org/wiki/Block_cipher_mode_of_operation#CBC)<sup>2</sup> |
| [seed](https://en.wikipedia.org/wiki/SEED) | - | [cbc](https://en.wikipedia.org/wiki/Block_cipher_mode_of_operation#CBC)<sup>2</sup> |
| [sm4](https://en.wikipedia.org/wiki/SM4_&#40;cipher&#41;) | - | [cbc](https://en.wikipedia.org/wiki/Block_cipher_mode_of_operation#CBC)<sup>2</sup> |
| [des-ede3](https://en.wikipedia.org/wiki/Triple_DES) | - | [cbc](https://en.wikipedia.org/wiki/Block_cipher_mode_of_operation#CBC)<sup>2</sup> |

<sup>1</sup> Uses [AEAD](https://en.wikipedia.org/wiki/AEAD) integrity.

<sup>2</sup> Uses [HMAC](https://en.wikipedia.org/wiki/HMAC) integrity.

<sup>3</sup> Requires recent enough OpenSSL.

## Modes Of Operation

Mail crypt plugin can operate using **either** global keys or folder keys.
Using both is not supported.

### Global keys

In this mode, all keying material is taken from the settings:
 * [[setting,crypt_global_public_key_file]]
 * [[setting,crypt_global_private_key]] - List of
   [[setting,crypt_private_key_file]] keys

You can use either Elliptic Curve (EC) keys (recommended) or RSA keys.
[[changed,mail_crypt_ml_kem_keys]] ML-KEM keys are also
supported with OpenSSL 3.3+. See below for examples using them. No key
generation is automatically performed.

A good solution for environments where no user folder sharing is needed is to
generate per-user EC key pair and encrypt that with something derived from
user's password. The benefit is that it can be easier to do key management
when you can do the EC re-encryption steps in case of password change in your
user database instead of dovecot's database.

You should not configure [[setting,crypt_user_key_curve]] when using global
keys.

#### Elliptic Curve (EC) Key

In order to generate an EC key, you must first choose a curve from the output
of this command:

```sh
openssl ecparam -list_curves
```

If you choose the curve `prime256v1`, generate an EC key with the command:

```sh
openssl ecparam -name prime256v1 -genkey | openssl pkey -out ecprivkey.pem
```

Then generate a public key out of your private EC key

```sh
openssl pkey -in ecprivkey.pem -pubout -out ecpubkey.pem
```

These keys can now be used with this configuration:

```doveconf[dovecot.conf]
mail_plugins {
  mail_crypt = yes
}

crypt_global_public_key_file = ecpubkey.pem
crypt_global_private_key main {
  crypt_private_key_file = ecprivkey.pem
  crypt_private_key_password = secret
}
```

##### Converting EC key to PKEY

If you have an EC private key which begins with something like:

```
-----BEGIN EC PRIVATE KEY-----
```

With possibly parameters like this before that:

```
-----BEGIN EC PARAMETERS-----
BgUrgQQACg==
-----END EC PARAMETERS-----
```

You must convert it to pkey format with:

```sh
openssl pkey -in oldkey.pem -out newkey.pem
```

Then `newkey.pem` can be used with mail-crypt plugin.

#### Using Edwards curve DSA (EdDSA)

[[added,mail_crypt_eddsa]]

You can use EdSDA keys by using algorithm `X25519` or `X448` (case sensitive).

To generate a suitable keypair, use

```sh
openssl genpkey -algorithm X448 -out edprivkey.pem
openssl pkey -in private.pem -pubout -out edpubkey.pem
```

Note that ED25519 keys are not suitable for X25519.

#### RSA key

::: warning
Use of RSA keys is discouraged, please use [[link,mail_crypt_ec_key,EC keys]]
instead.
:::

You can generate an unencrypted RSA private key in the pkey format with the
command:

```sh
openssl genpkey -algorithm RSA -out rsaprivkey.pem
```

Alternatively, you can generate a password encrypted private key with:

```sh
openssl genpkey -algorithm RSA -out rsaprivkey.pem -aes-128-cbc -pass pass:secret
```

This does make the password show up in the process listing, so it can be
visible for everyone on the system.

Regardless of whether you generated an unencrypted or password encrypted
private key, you can generate a public key out of it with:

```sh
openssl pkey -in rsaprivkey.pem -pubout -out rsapubkey.pem
```

These keys can then be used with this configuration:

```doveconf[dovecot.conf]
mail_plugins {
  mail_crypt = yes
}

crypt_global_public_key_file = rsapubkey.pem
crypt_global_private_key main {
  crypt_private_key_file = rsaprivkey.pem
  crypt_private_key_password = secret
}
```

### Folder Keys

In this mode, a key pair is generated for the user. Then for each folder a key
pair is generated. This folder is encrypted using the user key. A user
can have more than one key pair for reading, but only one can be active for
writing.

* [[setting,crypt_user_key_curve]] must be set.
* [[setting,mail_attribute]] must be set, as it is used to store the keys.

#### Unencrypted User Keys

In this version of the folder keys mode, each user's private key is stored
unencrypted on the server.

Example config for folder keys with Maildir:

```doveconf[dovecot.conf]
mail_plugins {
  mail_crypt = yes
}
mail_attribute {
  dict file {
    path = %{home}/Maildir/dovecot-attributes
  }
}

crypt_user_key_curve = secp521r1
```

#### Encrypted User Keys

In this version of the folder keys mode, the user's private key is stored
encrypted on the server.

Example config for mandatory encrypted folder keys with Maildir:

```doveconf[dovecot.conf]
mail_plugins {
  mail_crypt = yes
}
mail_attribute {
  dict file {
    path = %{home}/Maildir/dovecot-attributes
  }
}

crypt_user_key_curve = secp521r1
crypt_user_key_require_encrypted = yes
```

The password that is used to decrypt the user's private key must be
provided via the [[setting,crypt_user_key_password]] setting. See below.

#### Choosing Encryption Password

It is recommended to use a hash of the user's plaintext login password as the
encryption key password instead of the plaintext password directly. This way
the plaintext password is less likely to become visible accidentally, such as
in debug logs. Also using a strong hash makes the key more resistant against
brute force attacks.

Another issue that you must consider when using the login password is that
when the password changes, **you must re-encrypt the user private key**.

Instead of using the login password, another possibility could be to store the
encryption password in a separate database (e.g. SQL or LDAP).

Example config where the user's login password is used as the encryption key
password:

```doveconf[dovecot.conf]
passdb sql {
  query = SELECT email as user, password, '%{password | hash("pbkdf2")}' AS userdb_crypt_user_key_password \
    FROM virtual_users \
    WHERE email='%{user}'
}
```

## Base64-encoded Keys

Mail-crypt plugin can read keys that are base64 encoded. This is intended
mostly for providing PEM keys via userdb, because it may be difficult to get
userdb to return multi-line values.

Hence, this is possible:

::: code-group
```sh[Key Generation]
openssl ecparam -name secp256k1 -genkey | openssl pkey | base64 -w0 > ecprivkey.pem
base64 -d ecprivkey.pem | openssl ec -pubout | base64 -w0 > ecpubkey.pem
```

```doveconf[dovecot.conf]
mail_plugins {
  mail_crypt = yes
}
crypt_global_private_key main {
  # create the filter, but leave its settings empty
}

passdb static {
  password = pass
  fields {
    crypt_global_public_key_file = ecpubkey.pem
    crypt_global_private_key/main/private_key_file = inline:<base64-encoded content of ecprivkey.pem>
  }
}
```

:::

## Read-only Mode

If you have encrypted mailboxes that you need to read, but no longer want to
encrypt new mail, use empty [[setting,crypt_write_algorithm]] setting:

```doveconf[dovecot.conf]
crypt_write_algorithm =
crypt_global_private_key main {
  crypt_private_key_file = server.key
}
```

## mail-crypt-plugin and ACLs

If you are using global keys, mails can be shared within the key scope. The
global key can be provided with several different scopes:

* Global scope: key is configured in `dovecot.conf` file
* Per-user(group) scope: key is configured in userdb file

With folder keys, key sharing can be done to single user, or to multiple users.
When a key is shared to a single user, and the user has a public key available, the folder key is encrypted using recipient's public key. This requires the
`mail_crypt_acl` plugin, which will enable accessing the encrypted shared
folders.

If you have [[setting,crypt_acl_require_secure_key_sharing]] enabled, you can't
share the key to groups or someone with no public key.

## Decrypting Files Encrypted with mail-crypt Plugin

You can use [`decrypt.py`][https://github.com/dovecot/tools/blob/main/dcrypt-decrypt.py] to decrypt encrypted files.

## Settings

<SettingsComponent plugin="mail-crypt" />


## `fs-crypt`

`fs-crypt` is a [[link,fs,lib-fs wrapper]] that can encrypt and decrypt files.
It works similarly to the [[link,fs_compress,fs-compress wrapper]]. It can be
used to encrypt e.g.:

* External mail attachments ([[setting,mail_ext_attachment]])
<!-- @include: @docs/plugins/include/mail_crypt.inc -->

Note that `fs-crypt` and the [[plugin,fs-compress]] wrapper can be also
combined. Please make sure that compression is always applied before
encryption. See [[plugin,fs-compress]] for an example and more details about
compression.

### `fs-crypt` settings

See [[link,mail_crypt_settings]] for generic mail-crypt settings.

`fs-crypt` supports the same key types as `mail-crypt`.
[[changed,mail_crypt_ml_kem_keys]] ML-KEM keys are also
supported with OpenSSL 3.3+.

::: warning
[[changed,fs_crypt_require_encryption_keys]] fs-crypt requires encryption keys
by default.
:::

<SettingsComponent tag="fs-crypt" />

## Doveadm Commands

::: tip
For doveadm commands that are working with password protected keys, the global
`-o` option should be used to provide the password.  Example:

```sh
doveadm -o crypt_private_key_password=some_password <...doveadm command...>
```
:::

To encrypt/decrypt files manually, you can use:

```sh
doveadm \
  -o fs=crypt,posix \
  -o fs/crypt/fs_driver=crypt \
  -o fs/posix/fs_driver=posix \
  -o crypt_private_key_file=pubkey.pem \
  -o crypt_global_private_key=main \
  -o crypt_global_private_key/main/crypt_private_key_file=privkey.pem \
  fs get/put '' path/to/input-file [/path/to/output-file]
```

<DoveadmComponent plugin="mail-crypt" />
