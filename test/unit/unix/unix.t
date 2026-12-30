  $ dune exec ./roundtrip.exe
  ipv4 127.0.0.1 12345 true
  ipv6 ::1 54321 true

  $ dune exec ./tcp.exe
  tcp true

  $ dune exec ./unix_domain.exe
  unix ok
