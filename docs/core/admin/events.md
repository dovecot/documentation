---
layout: doc
title: Events Design
dovecotlinks:
  event_design: Events Design
  event_design_trace_ids:
    hash: trace-ids
    text: "Events Design: Trace Ids"
---

# Events Design

Dovecot supports events, which improves both logging and statistics.

::: tip
See Also:
* [[link,summary_events]],
* [[link,stats]],
* [[link,event_export]], and
* [[link,event_filter]].
:::

Each logging call can be attached to a specific event, which can provide more
metadata and context than just the log message string. This will eventually
allow implementing things like machine-parsable (e.g. `JSON`) log lines
containing key=value pairs, while still keeping the human readable text
available. Each logging event can also be captured and sent to stats, even if
it's not actually logged. Commonly statistics-related events are logged with
debug level.

Events have:

* Categories, such as `storage`, `mailbox` or `auth`.
* Fields, such as `user=foo@example.com` or `service=imap`.
* Creation timestamp with microsecond precision.
* Source code file and line number location when sending the event.
* It may have an easy human-readable name. This is important for events that
  are expected to be used for statistics, so they can be easily referred to.
* Forced debug-flag. Debug logging is enabled for this event regardless of
  the global debug log filters. A child event will inherit this flag.

Events are hierarchical, so they can have parent events. The events always
inherit all of their parents' categories and fields.

A child event can replace a parent's field, and it can also remove a
parent's field.

Ideally most events would have a parent hierarchy that reaches the top
event that was created for the current user/session. This allows statistics
to track which events happened due to which users. In some cases this may
not really be possible, such as an HTTP connection that is shared across
multiple users in the same process.

An event's lifetime is usually the same as the "object" it attaches to. For
example an IMAP client connection should have a single event created at the
beginning of the connection and destroyed at disconnection. The IMAP client
connection event could be used for logging things like "Client connected" and
"Client disconnected" and perhaps some other connection-specific events.
However, most of the logging should be done by new events that have the IMAP
client connection event as their parent.

::: tip
There's an automatic "duration" statistics field that is calculated from the
creation of the event to the (last) sending of the event, so for it to
make sense the event lifetime and its logging also needs to make sense.

So, for example, if the IMAP client connection event was used for logging
many things throughout the session, the "duration" field would make
little sense for most of those events.
:::

## Categories

The event categories are hierarchical. 

Example: `mail` category has parent `mailbox`, which has parent `storage`.
If an event filter contains `category=storage`, it will match the `mail`
and `mailbox` child categories as well.

::: tip
A category isn't the same as a service/process name, but there is a
`service:<name>` category.
:::

So, for example, IMAP process has an `imap` category for its IMAP-related
events, such as IMAP client connection and IMAP command related events.
Because most events would be child events under these IMAP events, they would
all inherit the `imap` category. So it would appear that using
`category=imap` filter would match most of the logging from imap process.
However, there would likely be some events that wouldn't have the IMAP client
as their parent event, so these wouldn't match the imap category.

## Fields

Each event can have any number of `key=value` fields. Parent event's
fields are inherited by the child event.

There are 4 types of fields:

* strings
* numbers (`intmax_t` = signed 64bit usually)
* timestamp (`struct timeval`)
* a list of strings

The fields can be used for various purposes:

* Filtering events with `field_name=value` matching
* Counting fields in statistics (most commonly number fields)
* They can include metadata that are internally used by the code. For example
  passing data from one plugin to others.
* Later on these fields can be used by the logging system.
* Field names should be consistent across the code. Besides making it easier
  for admins to configure the events, this allows statistics code to sum up
  fields from different unrelated events. 

  * Example: if all the networking events include `ip`, `net_in_bytes`, and
    `net_out_bytes` fields, statistics can globally track how much network
    traffic Dovecot is doing from its own point of view, regardless of whether
    it's HTTP traffic or IMAP traffic or something else.

## Trace Ids

[[added,trace_context_added]] An event can have a trace id, which its child
events inherit. A process generates one for each unit of work it serves,
unless the caller already sent one, and passes it on to the processes that do
the work for it. All the events of one unit of work, including the ones of
other processes, then have the same trace id. The id is used in
[[link,event_export_opentelemetry]], and it ends the error lines of the log,
see [[link,logging_trace_id]].

The unit of work is not the process. A process that serves many users, such as
`dict`, has a trace per request, not one for its whole lifetime.

| Process | Trace |
| ------- | ----- |
| `imap-login`, `pop3-login`, `submission-login`, `managesieve-login` | One per client connection. A trace id sent by a trusted proxy is used instead. |
| `imap`, `pop3`, `submission` | One per client session. It continues the trace of the login process. |
| `lmtp` | One per client connection. A trace id sent by a trusted proxy is used instead. |
| `dovecot-lda` | One per delivery, which is the whole process. The delivery is also a span, see [[link,event_export_opentelemetry_spans]]. |
| `auth` | One per authentication request and userdb lookup. It continues the trace of the service that made the request, and starts a new one for a request that has none. |
| `auth-worker` | Continues the trace of the auth request. |
| `dict` | One per `LOOKUP`, per `ITERATE` and per transaction. It continues the trace of the client, and starts a new one for a command that has none. `LOOKUP`, `ITERATE` and a transaction are spans too, see [[link,event_export_opentelemetry_spans]]. |
| `indexer` | None of its own. A request keeps the trace of the first request for the mailbox, and passes it to the worker. |
| `indexer-worker` | One per index request. It continues the trace of the requester, and starts a new one for a request that has none. |
| `imap-hibernate` | None of its own. It keeps the trace of a hibernated client and gives it back when the client is unhibernated. |
| `doveadm` | One per command, both on the command line and in `doveadm-server`. |
| `master`, `config`, `log` | Never. |
| `stats` | Never. An error it logs while handling an event sent from an IMAP command or an indexer-worker request has the trace id of that request. |
| `anvil`, `dns-client`, `imap-urlauth`, `imap-urlauth-worker`, `quota-status`, `script`, `script-login`, `rawlog`, `managesieve` | No trace id is generated. |
