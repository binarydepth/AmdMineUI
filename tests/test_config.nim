import std/[os, unittest]
import ../gui/config

suite "miner launch configuration":
  test "Ergo uses autolykos2 and arguments are not shell interpreted":
    let launch = makeLaunchConfig("teamredminer", 0, "stratum+ssl://pool:1234",
                                  "wallet; echo unsafe", "pass word", false)
    check launch.error == ""
    check launch.program == "teamredminer"
    check launch.args == @["-a", "autolykos2", "--disable_colors", "-o",
                           "stratum+ssl://pool:1234", "-u",
                           "wallet; echo unsafe", "-p", "pass word"]

  test "benchmark ignores pool credentials":
    let launch = makeLaunchConfig("./miner", 0, "", "", "secret", true)
    check launch.error == ""
    check launch.program == absolutePath("./miner")
    check launch.args == @["-a", "autolykos2", "--disable_colors", "--benchmark"]

  test "invalid inputs are rejected":
    check makeLaunchConfig("", 0, "", "", "", true).error.len > 0
    check makeLaunchConfig("miner", -1, "", "", "", true).error.len > 0
    check makeLaunchConfig("miner", algorithms.len, "", "", "", true).error.len > 0
    check makeLaunchConfig("miner", 0, "stratum+tcp://", "wallet", "", false).error.len > 0
    check makeLaunchConfig("miner", 0, "https://pool", "wallet", "", false).error.len > 0
    check makeLaunchConfig("miner", 0, "stratum+tcp://pool:1", " ", "", false).error.len > 0
