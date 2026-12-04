---
layout: doc
title: Caching
dovecotlinks:
  auth_caching: Authentication Caching
  auth_caching_key:
    hash: cache-key
    text: Authentication Cache Key
---

<script setup>
import SettingsComponent from '@components/SettingsComponent.vue'
</script>

# Authentication Caching

Dovecot supports caching the results of [[link,passdb]] and [[link,userdb]]
lookups. The following rules apply to using the authentication cache:

- Data is used from the cache if it's not expired ([[setting,auth_cache_ttl]]
  setting)

  - If authentication fails this time, but it didn't fail last time,
    it's assumed that the password has changed and a database lookup
    is done.

- If a database lookup fails because of some internal error, the lookup
  fails. Expired cache entries are not used.

  [[changed,settings_auth_cache_ttl_changed]] Older versions used the
  expired cache entry if the database lookup failed with an internal error.
  This was meant to allow logins while the database was temporarily down,
  but it was rarely useful and not worth the security risk: expired entries
  stay in the cache until they are evicted, so with a large cache stale
  authentication data could have been used indefinitely.

The authentication cache can be flushed with the
[[doveadm,auth cache flush]] command.

The [[doveadm,auth cache status]] command shows the number
of cache hits and misses, hit ratio, and cache size. You can use that
information for tuning the cache size and TTL. Pass `--reset` to clear
the hit/miss counters after reading them.

## Cache Key

[[changed,auth_cache_key_changed]]

Each cached lookup is stored under a cache key, which has to identify
everything the lookup result depends on. For SQL and LDAP databases the key
is derived automatically from the [[variable]] used in the query and in
[[setting,passdb_fields]] / [[setting,userdb_fields]]. For
[[link,auth_lua_initialization,Lua]] the script provides the key.

- Each expression that uses a provider, e.g.
  `%{event:local_name | default('none')}`, is added to the key as a whole,
  including its filters.

- The result variables of the database itself (`%{sql:...}`, `%{ldap:...}`,
  `%{ldap_multi:...}`, `%{lua:...}`) are left out, because they are the
  output of the lookup and not its input.

- If the key ends up empty, the auth process fails to start when the cache
  is enabled. This happens when the query and the fields contain only
  constants and the result variables of the database itself.

- If the key cannot be expanded for a request, the cache is not used for
  that request. This is rare, because a variable that fails in the key
  normally fails the lookup as well. An example is a missing event field
  that is used only as the `default` of a result variable, such as
  `%{sql:x | default(event:y)}`.

::: warning
Variables that change between requests reduce the usefulness of the cache.
`%{date:...}` and `%{time:...}` split the cache by time, and
`%{generate:...}` makes every key unique, so nothing is ever found from the
cache.
:::

## Settings

::: tip
Dovecot attempts to catch password changes (see the rules above), so the
cache TTL mainly controls how quickly other changes are noticed. For example
a user that was disabled in the database can still log in using the cached
data until the cache entry expires.
:::

<SettingsComponent tag="auth_cache" />

## Password Changing Scenarios

## Normal

1. User logs in with password X. The password X is added to cache and
   login succeeds.

2. Password is changed to Y.

3. User logs in with password Y. The cached password X doesn't match Y,
   but since the previous authentication was successful Dovecot does
   another backend passdb lookup to see if the password changed. It did,
   so the password Y is cached and login succeeds.

## Old Cached Password

1. User logs in with password X. The password X is added to cache and
   login succeeds.

2. Password is changed to Y.

3. User logs in with password X. The cached password X matches X, so
   login succeeds.

## Early Change

1. User logs in with password X. The password X is added to cache and
   login succeeds.

2. User logs in with password Y. The cached password X doesn't match Y,
   but since the previous authentication was successful Dovecot does
   another backend passdb lookup to see if the password changed. It
   didn't, so the login fails.

3. Password is changed to Y.

4. User logs in with password Y. The cached password X doesn't match Y
   and the previous authentication was unsuccessful, so Dovecot doesn't
   bother doing another backend passdb lookup (until cache TTL expires).
   The login fails.
