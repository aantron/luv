let target = "probe57-target"

let mode =
  if Array.length Sys.argv > 1 then Sys.argv.(1) else "immediate"

let error_string = function
  | Ok value -> value
  | Error code ->
    Printf.sprintf "%s (%s)"
      (Luv.Error.strerror code)
      (Luv.Error.err_name code)

let event_names events =
  let name = function
    | `CHANGE -> "CHANGE"
    | `RENAME -> "RENAME"
  in
  events |> List.map name |> String.concat ","

let () =
  if not (List.mem mode ["immediate"; "nowait"; "sleep"; "timer"]) then begin
    Printf.printf "PROBE57[%s]: unknown_mode\n%!" mode;
    exit 1
  end;

  (try Sys.remove target with Sys_error _ -> ());
  open_out target |> close_out;

  match Luv.FS_event.init () with
  | Error code ->
    Printf.printf "PROBE57[%s]: init_error %s\n%!"
      mode (error_string (Error code))
  | Ok event ->
    match Luv.Timer.init () with
    | Error code ->
      Printf.printf "PROBE57[%s]: timer_init_error %s\n%!"
        mode (error_string (Error code))
    | Ok timeout_timer ->
      match Luv.Timer.init () with
      | Error code ->
        Printf.printf "PROBE57[%s]: write_timer_init_error %s\n%!"
          mode (error_string (Error code))
      | Ok write_timer ->
        let outcome = ref None in
        let started = ref (Unix.gettimeofday ()) in

        let stop_event () =
          match Luv.FS_event.stop event with
          | Ok () -> ()
          | Error code ->
            Printf.printf "PROBE57[%s]: stop_error %s\n%!"
              mode (error_string (Error code))
        in

        let finish text =
          if !outcome = None then outcome := Some text;
          stop_event ();
          Luv.Handle.close event ignore;
          Luv.Handle.close timeout_timer ignore;
          Luv.Handle.close write_timer ignore
        in

        let timeout_callback () =
          if !outcome = None then begin
            let elapsed_ms = (Unix.gettimeofday () -. !started) *. 1000. in
            outcome :=
              Some (Printf.sprintf "timeout elapsed_ms=%.1f" elapsed_ms)
          end;
          stop_event ();
          Luv.Handle.close event ignore;
          Luv.Handle.close timeout_timer ignore;
          Luv.Handle.close write_timer ignore
        in

        let event_callback result =
          let elapsed_ms = (Unix.gettimeofday () -. !started) *. 1000. in
          let text =
            match result with
            | Ok (filename, events) ->
              let filename =
                match filename with
                | Some name -> name
                | None -> "<none>"
              in
              Printf.sprintf
                "event filename=%s events=[%s] elapsed_ms=%.1f"
                filename (event_names events) elapsed_ms
            | Error code ->
              Printf.sprintf "event_error %s elapsed_ms=%.1f"
                (error_string (Error code)) elapsed_ms
          in
          finish text
        in

        let write_file () =
          started := Unix.gettimeofday ();
          let oc = open_out target in
          Printf.fprintf oc "foo";
          close_out oc
        in

        let write_timer_callback () =
          if !outcome = None then write_file ();
          Luv.Handle.close write_timer ignore
        in

        (match Luv.Timer.start timeout_timer 1000 timeout_callback with
         | Ok () -> ()
         | Error code ->
           outcome :=
             Some (Printf.sprintf "timer_start_error %s"
                     (error_string (Error code))));

        Luv.FS_event.start event target event_callback;
        if !outcome = None then begin
          match mode with
          | "immediate" ->
            write_file ()
          | "nowait" ->
            Luv.Loop.run ~mode:`NOWAIT () |> ignore;
            if !outcome = None then write_file ()
          | "sleep" ->
            Unix.sleepf 0.1;
            if !outcome = None then write_file ()
          | "timer" ->
            (match Luv.Timer.start write_timer 100 write_timer_callback with
             | Ok () -> ()
             | Error code ->
               finish
                 (Printf.sprintf "write_timer_start_error %s"
                    (error_string (Error code))))
          | _ -> ()
        end;

        Luv.Loop.run () |> ignore;

        let text =
          match !outcome with
          | Some text -> text
          | None -> "no_outcome"
        in
        Printf.printf "PROBE57[%s]: %s\n%!" mode text;
        (try Sys.remove target with Sys_error _ -> ())
