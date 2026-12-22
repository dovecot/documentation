 * The `lfill` and `rfill` [[link,settings_variables]] filters now fail if the
   filler is empty. Earlier this hung the process, except when the value was
   already long enough.
 * The results of the `hex` filter, the `encrypt` filter without `raw`, and
   maths operations are no longer hex-encoded when their input is binary, e.g.
   the output of `unhexlify` or a hash filter.
 * The `hash`, `md5` and `sha*` filters now fail if `rounds` is less than 1.
   Earlier the input was returned unhashed.
 * The `encrypt` and `decrypt` filters now fail if `rounds` is more than
   1 000 000, also when it comes from the encrypted value.
 * Maths operations now fail if the result does not fit in a 64-bit signed
   integer. Earlier the result was wrong.
