(* Luv.Process.spawn passes luv_spawn memory owned by OCaml values.
   luv_spawn releases the runtime lock around uv_spawn, so a GC can run during the call.
   If any of those values is unreachable by then, the GC can free its memory,
   and uv_spawn reads freed memory: spawn fails with EFAULT or EINVAL, or the
   process crashes.

   This test spawns the Unix [true] binary many times with a large environment, while a second
   domain runs full major collections. It prints the number of spawns, then
   every kind of failure (spawn returning an error, or the child exiting with a
   non-zero status) with its count.

   The number of spawns can be given on the command line:

     dune exec test/unit/process/spawn_gc.exe -- 3000 *)

let spawns =
  if Array.length Sys.argv > 1 then int_of_string Sys.argv.(1) else 200

let environment =
  ("PATH", "/usr/bin:/bin") ::
  List.init 40 (fun i ->
    Printf.sprintf "LUV_TEST_VARIABLE_%i" i, String.make 120 'x')

let completed = ref 0
let failures = Hashtbl.create 1

let failed reason =
  let count = try Hashtbl.find failures reason with Not_found -> 0 in
  Hashtbl.replace failures reason (count + 1)

let () =
  let stop = Atomic.make false in
  let churn =
    Domain.spawn begin fun () ->
      while not (Atomic.get stop) do
        ignore (Sys.opaque_identity (Array.make 512 0));
        Gc.major ()
      done
    end
  in

  let rec spawn index =
    if index < spawns then
      let result =
        Luv.Process.spawn
          "true" ["true"; "argument-one"; "argument-two"] ~environment
            ~on_exit:begin fun process ~exit_status ~term_signal:_ ->

          Luv.Handle.close process ignore;
          incr completed;
          if exit_status <> 0L then
            failed (Printf.sprintf "exited with status %Li" exit_status);
          spawn (index + 1)
        end
      in
      match result with
      | Ok _ -> ()
      | Error error ->
        incr completed;
        failed (Luv.Error.err_name error);
        spawn (index + 1)
  in
  spawn 0;
  ignore (Luv.Loop.run ());

  Atomic.set stop true;
  Domain.join churn;

  let failures =
    Hashtbl.fold (fun reason count acc -> (reason, count)::acc) failures []
    |> List.sort compare
  in
  let total =
    List.fold_left (fun total (_, count) -> total + count) 0 failures in
  Printf.printf "%i spawns, %i failures\n" !completed total;
  failures |> List.iter (fun (reason, count) ->
    Printf.printf "%s: %i\n" reason count)
