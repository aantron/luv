let () =
  if Sys.win32 then
    Luv.Unix.Sockaddr.from_unix (Unix.ADDR_UNIX "test")
    |> error [`EAFNOSUPPORT] "unix from_unix" (fun () ->
      print_endline "unix ok")

  else begin
    let path = "/tmp/luv-test.sock" in
    Luv.Unix.Sockaddr.from_unix (Unix.ADDR_UNIX path)
    |> ok "unix from_unix" @@ fun sockaddr ->
    Luv.Unix.Sockaddr.to_unix sockaddr
    |> ok "unix to_unix" @@ fun roundtripped ->
    match roundtripped with
    | Unix.ADDR_UNIX actual_path when actual_path = path ->
      Luv.Unix.Sockaddr.from_unix
        (Unix.ADDR_UNIX (String.make 1000 'a'))
      |> error [`ENAMETOOLONG] "unix long path" (fun () ->
        print_endline "unix ok")
    | _ -> print_endline "unix mismatch"
  end
