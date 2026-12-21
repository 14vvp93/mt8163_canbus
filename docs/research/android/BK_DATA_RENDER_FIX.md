# DATA render fix
Field splitting used overescaped Java regex and literal backslash-n instead of newline. Correct delimiter to literal pipe with surrounding spaces and normalize actual newlines. User reports diagnostics working but DATA blank. Physical confirmation pending. No firmware changes.
