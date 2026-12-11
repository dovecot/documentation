---
layout: doc
title: Regular Expressions
dovecotlinks:
  settings_regex: Regular Expressions
  settings_regex_matching:
    hash: matching
    text: regular expression matching
  settings_regex_replacement:
    hash: replacement
    text: regular expression replacement
  settings_regex_escaping:
    hash: escaping
    text: escaping a regular expression
  settings_regex_limits:
    hash: limits
    text: regular expression limits
---

# Regular Expressions

Dovecot matches regular expressions with PCRE2, using
[Perl-compatible regular expression syntax](https://www.pcre.org/current/doc/html/pcre2pattern.html).

Regular expressions are used in the following settings:

| Where | Use |
| ----- | --- |
| The `regexp` [[link,settings_variables_filters,variable filter]] | Replaces the first match in a value. |
| The `~` and `!~` comparators of the `if` and `switch` filters, see [[link,conditionals]] | Match a value against a pattern. |

Sieve scripts can match regular expressions with the `:regex` match type, see
[[link,sieve_regex]].

## Matching

The pattern is not anchored, so it can match anywhere in the value. Use `^`
and `$` to require a full match. A pattern that can only match an empty string
never matches.

No matching option is set outside the pattern, so matching is case-sensitive.
Options are set inline at the start of the pattern:

 * `(?i)` ignores case
 * `(?s)` lets `.` match a newline
 * `(?m)` lets `^` and `$` match at newlines
 * `(?x)` ignores whitespace and `#` comments in the pattern

Matching works on characters instead of bytes and uses Unicode character
properties, e.g. `\w` and `\d` also match non-ASCII letters and digits.

## Replacement

The `regexp` filter replaces the first match of the pattern. A value that the
pattern doesn't match is left as it is.

In the replacement, `\0` is the whole match and `\1` to `\9` are the first
nine capture groups. A digit after `\0` to `\9` is a literal digit, e.g. `\10`
is capture group 1 followed by `0`, where `${10}` is capture group 10.
[[changed,var_expand_regexp_replacement]] A group that the pattern doesn't
have, or that didn't take part in the match, causes an error.

The PCRE2 replacement syntax is also supported:

| Replacement | Expands to |
| ----------- | ---------- |
| `$1`, `${1}` | Capture group 1. Group 10 is `$10` or `${10}`. |
| `$0`, `$&` | The whole match. |
| `${name}` | The named capture group `name`. |
| `$$` | A literal `$` character. |

A `$` character that is not part of any of these causes an error.

## Escaping

A backslash inside a filter parameter is escaped with another backslash, so a
backslash in the pattern and in the replacement is written twice. The config
parser removes one layer of backslash escapes from a setting value inside
quotes, so there it is written four times:

```doveconf[dovecot.conf]
# Both turn user@example.com into example.com/user:
mail_path = /var/mail/%{user | regexp('^([^@]+)@(.+)$', '\\2/\\1')}
mail_path = "/var/mail/%{user | regexp('^([^@]+)@(.+)$', '\\\\2/\\\\1')}"
```

In a value that is not inside quotes and contains `$`, the parser expands
`$SET:` and `$ENV:` words and collapses runs of spaces, so quote the value when
the pattern or the replacement has consecutive spaces.

## Limits

A pattern can have at most 100 capture groups
[[changed,regex_capture_group_limit]] and is rejected with `too many capture
groups (maximum 100)` if it has more. Groups that don't need to be captured can
be changed into non-capturing groups, e.g. `(?:...)`.

Matching is limited in depth, in steps and in CPU time as well, each with its
own error: `matching depth limit exceeded` for a pattern that recurses or
repeats a group too many times, `match limit exceeded` for a backtracking
pattern that takes too many steps, and `CPU time limit exceeded` after about a
second of CPU time.

All of these are reported when the setting is expanded, which happens at lookup
time instead of when the configuration is read, so `doveconf` doesn't report
them.
