 * In the replacement of the var-expand
   [[link,settings_variables_filters,`regexp` filter]], a digit after `\0` to
   `\9` is now a literal digit: `\10` was capture group 10 and is now group 1
   followed by `0`. A group above 9 is referenced as `${10}`, see
   [[link,settings_regex_replacement]].
