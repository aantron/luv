(* This file is part of Luv, released under the MIT license. See LICENSE.md for
   details, or visit https://github.com/aantron/luv/blob/master/LICENSE.md. *)



module C = Luv__C
module Error = Luv.Error

module Os_fd =
struct
  module Fd =
  struct
    include Luv.Os_fd.Fd

    external from_unix_helper : Unix.file_descr -> nativeint -> unit =
      "luv_unix_fd_to_os_fd"

    let from_unix unix_fd =
      let os_fd = Ctypes.make C.Types.Os_fd.t in
      let storage = Ctypes.(raw_address_of_ptr (to_voidp (addr os_fd))) in
      from_unix_helper unix_fd storage;
      if C.Functions.Os_fd.is_invalid_handle_value os_fd then
        Error `EBADF
      else
        Ok os_fd

    external to_unix_helper : nativeint -> Unix.file_descr =
      "luv_os_fd_to_unix_fd"

    let to_unix os_fd =
      to_unix_helper (Ctypes.(raw_address_of_ptr (to_voidp (addr os_fd))))
  end

  module Socket =
  struct
    include Luv.Os_fd.Socket

    external from_unix_helper : Unix.file_descr -> nativeint -> unit =
      "luv_unix_fd_to_os_socket"

    let from_unix unix_fd =
      let os_socket = Ctypes.make C.Types.Os_socket.t in
      let storage = Ctypes.(raw_address_of_ptr (to_voidp (addr os_socket))) in
      from_unix_helper unix_fd storage;
      if C.Functions.Os_fd.is_invalid_socket_value os_socket then
        Error `EBADF
      else
        Ok os_socket

    external to_unix_helper : nativeint -> Unix.file_descr =
      "luv_os_socket_to_unix_fd"

    let to_unix os_socket =
      to_unix_helper (Ctypes.(raw_address_of_ptr (to_voidp (addr os_socket))))
  end
end

module Sockaddr =
struct
  include Luv.Sockaddr

  let to_luv_error = function
    | Unix.ENAMETOOLONG -> `ENAMETOOLONG
    | Unix.ENOENT -> `ENOENT
    | Unix.EAFNOSUPPORT -> `EAFNOSUPPORT
    | Unix.EINVAL -> `EINVAL
    | _ -> `UNKNOWN

  external from_unix_helper : Unix.sockaddr -> nativeint -> int =
    "luv_unix_sockaddr_to_luv"

  let from_unix unix_sockaddr =
    match unix_sockaddr with
    | Unix.ADDR_UNIX _ when Sys.os_type = "Win32" ->
      Error `EAFNOSUPPORT
    | _ ->
      let storage = Ctypes.make C.Types.Sockaddr.storage in
      let pointer = Ctypes.(raw_address_of_ptr (to_voidp (addr storage))) in
      try
        let length = from_unix_helper unix_sockaddr pointer in
        Ok (make storage length)
      with Unix.Unix_error (error, _, _) ->
        Error (to_luv_error error)

  external to_unix_helper : nativeint -> int -> Unix.sockaddr =
    "luv_unix_sockaddr_to_unix"

  let to_unix sockaddr =
    match length sockaddr with
    | 0 -> Error `EAFNOSUPPORT
    | address_length ->
      let pointer =
        Ctypes.(raw_address_of_ptr (to_voidp (as_sockaddr sockaddr))) in
      let result =
        try
          Ok (to_unix_helper pointer address_length)
        with Unix.Unix_error (error, _, _) ->
          Error (to_luv_error error)
      in
      ignore (Sys.opaque_identity sockaddr);
      result
end
