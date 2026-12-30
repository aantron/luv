let print_inet name address =
  Luv.Unix.Sockaddr.from_unix address
  |> ok (name ^ " from_unix") @@ fun sockaddr ->
  Luv.Unix.Sockaddr.to_unix sockaddr
  |> ok (name ^ " to_unix") @@ fun roundtripped ->
  match roundtripped with
  | Unix.ADDR_INET (actual_address, actual_port) ->
    let expected_address = Unix.string_of_inet_addr actual_address in
    let matches_luv =
      Luv.Sockaddr.to_string sockaddr = Some expected_address
      && Luv.Sockaddr.port sockaddr = Some actual_port
    in
    Printf.printf "%s %s %i %b\n"
      name expected_address actual_port matches_luv
  | Unix.ADDR_UNIX _ ->
    print_endline (name ^ " mismatch: ADDR_UNIX")

let () =
  print_inet "ipv4"
    (Unix.ADDR_INET (Unix.inet_addr_of_string "127.0.0.1", 12345));
  print_inet "ipv6"
    (Unix.ADDR_INET (Unix.inet6_addr_loopback, 54321))
