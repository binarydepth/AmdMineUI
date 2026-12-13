import config

{.compile: "qt_bridge.cpp".}
{.passC: "-std=c++17".}

type StartCallback = proc(executable: cstring; algorithm: cint;
  pool, user, password: cstring; benchmark: cint) {.cdecl.}

proc uiInit() {.importc: "ui_init", header: "qt_bridge.h".}
proc uiAddAlgorithm(label: cstring) {.importc: "ui_add_algorithm", header: "qt_bridge.h".}
proc uiSetStartCallback(callback: StartCallback) {.importc: "ui_set_start_callback", header: "qt_bridge.h".}
proc uiError(message: cstring) {.importc: "ui_error", header: "qt_bridge.h".}
proc uiStart(program: cstring; args: ptr cstring; count: cint) {.importc: "ui_start", header: "qt_bridge.h".}
proc uiExec(): cint {.importc: "ui_exec", header: "qt_bridge.h".}

proc startMiner(executable: cstring; algorithm: cint; pool, user, password: cstring;
                benchmark: cint) {.cdecl.} =
  let config = makeLaunchConfig($executable, int(algorithm), $pool, $user,
                                $password, benchmark != 0)
  if config.error.len != 0:
    uiError(config.error.cstring)
    return
  var cargs: seq[cstring]
  for arg in config.args:
    cargs.add(arg.cstring)
  uiStart(config.program.cstring, addr cargs[0], cint(cargs.len))

when isMainModule:
  uiInit()
  for (id, label) in algorithms:
    uiAddAlgorithm((label & " (" & id & ")").cstring)
  uiSetStartCallback(startMiner)
  quit(int(uiExec()))
