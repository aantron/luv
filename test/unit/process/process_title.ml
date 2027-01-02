let () =
  Luv.Process.setup_args Sys.argv;

  begin
    match Luv.Process.set_title "luv" with
    | Ok () -> ()
    | Error error -> print_endline (Luv.Error.err_name error)
  end;

  begin
    match Luv.Process.get_title () with
    | Ok title -> print_endline title
    | Error error -> print_endline (Luv.Error.err_name error)
  end
