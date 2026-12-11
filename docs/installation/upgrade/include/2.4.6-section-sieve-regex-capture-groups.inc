#### Sieve :regex Capture Groups

A Sieve `:regex` key can now have at most 100 capture groups, see
[[link,sieve_regex_limits]]. A key with more groups fails to compile.

A `:regex` match that sets no capture group, because the pattern has none or
none of them took part, now sets `${0}` to the whole match and replaces the
match values of an earlier match. Previously the earlier values stayed in
place, so `${1}` could still return a group of a previous match.
