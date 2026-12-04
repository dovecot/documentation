---
layout: doc
title: Cassandra
dovecotlinks:
  sql_cassandra: Cassandra configuration
  sql_cassandra_consistency:
    hash: consistency
    text: "Cassandra: Consistency"
  sql_cassandra_fallback_consistency:
    hash: fallback-consistency
    text: "Cassandra: Fallback Consistency"
  sql_cassandra_local_datacenter:
    hash: local-datacenter
    text: "Cassandra: Local Datacenter"
  sql_cassandra_metrics:
    hash: metrics
    text: "Cassandra: Metrics"
---

<script setup>
import SettingsComponent from '@components/SettingsComponent.vue'
</script>

# SQL Driver: Cassandra

Driver name `cassandra`.

Driver for Apache Cassandra CQL server.

To compile support for this driver, you need to have
[DataStax C/C++ driver](https://docs.datastax.com/en/developer/cpp-driver/index.html)
and headers installed.

## Settings

<SettingsComponent tag="sql-cassandra" />

## SSL/TLS Settings

Not all of Dovecot SSL settings are supported by the Cassandra library. Below
is the list of supported settings:

<SettingsComponent tag="ssl-cassandra" />

## Local Datacenter

Queries are sent only to the Cassandra nodes in the local datacenter. The
local datacenter is also used by the `local-one`, `local-quorum` and
`local-serial` consistency levels.

The local datacenter is configured with
[[setting,cassandra_local_datacenter]]. If it's empty, the local datacenter is
the datacenter of whichever [[setting,cassandra_hosts]] node happens to answer
first when connecting. This is nondeterministic if [[setting,cassandra_hosts]]
contains nodes from multiple datacenters. So with multiple datacenters
[[setting,cassandra_local_datacenter]] should always be set:

```doveconf[dovecot.conf]
cassandra_local_datacenter = dc1
```

## Consistency

Consistency levels in Cassandra can be configured to manage availability
versus data accuracy. The `local-*` consistency levels refer to the
[local datacenter](#local-datacenter).

### Read Consistency

#### `any`

::: danger
Not supported for reads.
:::

#### `local-serial`

Allows reading the current (and possibly uncommitted) state of data without
proposing a new addition or update.

If a `SERIAL` read finds an uncommitted transaction in progress, it will
commit the transaction as part of the read.

Local serial is confined to datacenter.

#### `serial`

Allows reading the current (and possibly uncommitted) state of data without
proposing a new addition or update.

If a `SERIAL` read finds an uncommitted transaction in progress, it will
commit the transaction as part of the read.

#### `one`

Returns a response from the closest replica, as determined by the snitch.

#### `two`

Returns the most recent data from two of the closest replicas.

#### `three`

Returns the most recent data from three of the closest replicas.

#### `local-quorum`

Returns the record after a quorum of replicas in the current datacenter as
the coordinator has reported.

#### `quorum`

Returns the record after a quorum of replicas from all datacenters has
responded.

#### `each-quorum`

::: danger
Not supported for reads.
:::

#### `all`

Returns the record after all replicas have responded. The read operation
will fail if a replica does not respond.

### Write/Delete Consistency

#### `any`

At least one node must succeed in the operation.

#### `local-serial`

::: danger
Not supported for writes.
:::

#### `serial`

::: danger
Not supported for writes.
:::

#### `one`

Operation must be at least in commit log and one memory table of one replica.

#### `two`

Operation must be at least in commit log and one memory table of two replicas.

#### `three`

Operation must be at least in commit log and one memory table of three
replicas.

#### `local-quorum`

A write must be written to the commit log and memory table on a quorum of
replica nodes in the same datacenter as the coordinator.

#### `quorum`

A write must be written to the commit log and memory table on a quorum of
replica nodes across all datacenters.

#### `each-quorum`

A write must be written to the commit log and memory table on a quorum of
replica nodes in each datacenter.

#### `all`

A write must be written to the commit log and memtable on all replica nodes
in the cluster for that partition.

## Fallback Consistency

[[changed,cassandra_fallback_breaker]]

Queries are normally sent with the primary consistency
([[setting,cassandra_read_consistency]],
[[setting,cassandra_write_consistency]] and
[[setting,cassandra_delete_consistency]]). If the corresponding fallback
consistency ([[setting,cassandra_read_fallback_consistency]],
[[setting,cassandra_write_fallback_consistency]] or
[[setting,cassandra_delete_fallback_consistency]]) is different, failures
caused by unavailable or overloaded Cassandra nodes are handled like this:

1. The query is retried with the primary consistency up to
   [[setting,cassandra_primary_retry_count]] times, because the error may be
   transient (e.g. a timeout reported by the Cassandra server). This step is
   skipped and the query goes directly to step 2 if:
   * Cassandra reports that there aren't enough replicas available,
   * no hosts are available,
   * the query timed out on the client side, or
   * the queries have already been switched to the fallback consistency
     (step 3).
2. The query is retried with the fallback consistency.
3. If [[setting,cassandra_fallback_failure_threshold]] consecutive queries of
   the same type (read, write or delete) have failed with the primary
   consistency within [[setting,cassandra_fallback_window]], all the following
   queries of that type are sent directly with the fallback consistency. A
   query that succeeds with the primary consistency resets the count, so
   problems that affect only some of the queries (e.g. a single slow replica)
   don't switch all the queries to the fallback consistency.

While the fallback consistency is being used, queries are periodically still
sent with the primary consistency. The first such query is sent after 50
milliseconds, and the interval is doubled after each failure up to the
maximum of 10 seconds. Once a query with the primary consistency succeeds,
the primary consistency is used again for all queries.

Each retry may take up to [[setting,cassandra_request_timeout]]. Keep in mind
that the caller may give up earlier - for example the dict client waits for
the dict server's reply for at most 65 seconds.

Setting [[setting,cassandra_fallback_failure_threshold,1]] and
[[setting,cassandra_primary_retry_count,0]] restores the behavior of older
versions, where a single failure switched all the following queries to the
fallback consistency.

## Metrics

This describes the format of the JSON output produced when the metrics
configuration option is activated.

Source: https://docs.datastax.com/en/developer/cpp-driver/latest/api/struct.CassMetrics/index.html

::: details
```json
{
    "Requests": {
        # Minimum in microseconds
        "min": [Number: integer],
        # Maximum in microseconds
        "max": [Number: integer],
        # Mean in microseconds
        "mean": [Number: integer],
        # Standard deviation in microseconds
        "stddev": [Number: integer],
        # Median in microseconds
        "median": [Number: integer],
        # 75th percentile in microseconds
        "percentile_75th": [Number: integer],
        # 95th percentile in microseconds
        "percentile_95th": [Number: integer],
        # 98th percentile in microseconds
        "percentile_98th": [Number: integer],
        # 99th percentile in microseconds
        "percentile_99th": [Number: integer],
        # 99.9th percentile in microseconds
        "percentile_999th": [Number: integer],
        # Mean rate in requests per second
        "mean_rate": [Number: fraction],
        # 1 minute rate in requests per second
        "one_minute_rate": [Number: fraction],
        # 5 minute rate in requests per second
        "five_minute_rate": [Number: fraction],
        # 15 minute rate in requests per second
        "fifteen_minute_rate": [Number: fraction]
    },
    "stats": {
        # The total number of connections
        "total_connections": [Number: integer],
        # The number of connections available to take requests
        "available_connections": [Number: integer],
        # Occurrences when requests exceeded a pool's water mark
        "exceeded_pending_requests_water_mark": [Number: integer],
        # Occurrences when number of bytes exceeded a connection's water mark
        "exceeded_write_bytes_water_mark": [Number: integer]
    },
    "queries": {
        # Number of queries sent to Cassandra
        "sent": [Number: integer],
        # Number of successful responses
        "recv_ok": [Number: integer],
        # Number of requests that couldn’t be sent, because the local
        # Cassandra driver’s queue was full.
        "recv_err_queue_full": [Number: integer],
        # Number of requests that didn’t succeed because the Cassandra
        # driver couldn’t connect to the server.
        "recv_err_no_hosts": [Number: integer],
        # Number of requests that didn’t succeed because the Cassandra
        # driver timed out while waiting for response from server.
        "recv_err_client_timeout": [Number: integer],
        # Number of requests that didn’t succeed because the Cassandra
        # server reported a timeout communicating with other nodes.
        "recv_err_server_timeout": [Number: integer],
        # Number of requests which couldn’t succeed, because not enough
        # Cassandra nodes were available for the consistency level.
        "recv_err_server_unavailable": [Number: integer]
        # Number of requests which couldn’t succeed for other reasons.
        "recv_err_other": [Number: integer]
    },
    "errors": {
        # Occurrences of a connection timeout
        "connection_timeouts": [Number: integer],
        # [No description provided]
         "pending_request_timeouts": [Number: integer],
        # Occurrences of requests that timed out waiting for a connection
        "request_timeouts": [Number: integer]
    }
}
```
:::
