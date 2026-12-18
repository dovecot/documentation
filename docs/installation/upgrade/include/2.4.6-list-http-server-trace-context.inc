 * The HTTP servers, such as the [[link,doveadm_http_api]], now read
   [[setting,login_trusted_networks]]. A request from a trusted network can
   set the trace of its events with a W3C `traceparent` header. An entry that
   is not a valid network is skipped, and logged once when the server starts.
