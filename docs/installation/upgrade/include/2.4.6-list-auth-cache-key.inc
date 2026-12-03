 * The [[link,auth_caching_key,authentication cache key]] of SQL, LDAP and
   Lua databases is derived differently:
    * Variables from providers, e.g. `%{event:remote_ip}`, are now part of
      the cache key. Earlier only `%{passdb:...}` and `%{userdb:...}` were
      kept, so a lookup that depended on any other provider was cached per
      user only. Only the result variables of the database itself
      (`%{sql:...}`, `%{ldap:...}`, `%{ldap_multi:...}`, `%{lua:...}`) are
      left out.
    * As a consequence `%{date:...}` and `%{time:...}` in a query or in
      [[setting,passdb_fields]] / [[setting,userdb_fields]] split the cache
      by time, and `%{generate:...}` prevents caching entirely.
    * The whole expression is used in the cache key, including its filters.
      A `default` filter given for a variable that may be missing, such as
      an event field, therefore applies to the cache key as well.
    * If the cache key is empty, i.e. the query and the fields contain only
      constants and the result variables of the database itself, the auth
      process fails to start when the cache is enabled. The same applies to
      a Lua cache key function returning such a key.
    * If the cache key cannot be expanded for a request, the cache is skipped
      for that request. Earlier a truncated key was used.
