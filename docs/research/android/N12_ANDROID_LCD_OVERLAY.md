# LCD overlay state

Pure Java single-owner overlay state captures latest valid stock command 07, refuses activation without original, substitutes only valid source text commands, restores latest original and clears on reset. Caller must serialize with stock sendData and commit state only after successful writes. No live hook or Binder LCD operation yet. Physical disconnect restoration not guaranteed.
