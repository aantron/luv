let show_name type_ =
  match Luv.Handle.Kind.to_string type_ with
  | Some name -> print_endline name
  | None -> print_endline "None"

let () =
  List.iter show_name [
    `UNKNOWN;
    `ASYNC;
    `CHECK;
    `FS_EVENT;
    `FS_POLL;
    `HANDLE;
    `IDLE;
    `NAMED_PIPE;
    `POLL;
    `PREPARE;
    `PROCESS;
    `STREAM;
    `TCP;
    `TIMER;
    `TTY;
    `UDP;
    `SIGNAL;
    `FILE;
  ]

let () =
  print_newline ();
  match Luv.Pipe.pipe () with
  | Error error -> print_endline
    (Luv.Error.err_name error)
  | Ok (read_end, write_end) ->
    show_name (Luv.Handle.guess read_end);
    Luv.File.Sync.close read_end |> ignore;
    Luv.File.Sync.close write_end |> ignore
