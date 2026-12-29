 * Error, fatal and panic log lines now end with `(trace-id: <id>)` if the
   request has a trace id. A log parser that expects the message at the end of
   the line, such as a regular expression anchored with `$`, needs to be
   adjusted. See [[link,logging_trace_id]].
