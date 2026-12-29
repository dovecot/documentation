 * The `mode` field of the [[event,auth_policy_request_finished]] event is now
   `allow_before_auth` or `allow_after_auth` for the two allow requests,
   instead of `allow`. The log prefix of policy requests is now e.g.
   `policy(allow_before_auth): ` instead of `policy: `. Event filters on
   `mode=allow` and log matching on the old prefix need to be changed. See
   [[link,auth_policy]].
