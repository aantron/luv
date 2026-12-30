let () =
  Luv.Unix.Sockaddr.from_unix
    (Unix.ADDR_INET (Unix.inet_addr_loopback, 0))
  |> ok "tcp from_unix" @@ fun address ->
  Luv.TCP.init () |> ok "tcp init" @@ fun tcp ->
  Luv.TCP.bind tcp address |> ok "tcp bind" @@ fun () ->
  Luv.TCP.getsockname tcp |> ok "tcp getsockname" @@ fun bound ->
  Luv.Unix.Sockaddr.to_unix bound
  |> ok "tcp to_unix" @@ fun result ->
  Luv.Handle.close tcp ignore;
  match result with
  | Unix.ADDR_INET (_, port) ->
    Printf.printf "tcp %b\n" (port > 0)
  | Unix.ADDR_UNIX _ ->
    print_endline "tcp mismatch"
