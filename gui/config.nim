import std/[os, strutils]

const algorithms* = [
  ("autolykos2", "Ergo"), ("ethash", "Ethash"),
  ("etchash", "Ethereum Classic"), ("kawpow", "Ravencoin"),
  ("abel", "Abelian"), ("fishhash", "Iron Fish (documented)"),
  ("firopow", "Firo"), ("mtp_firopow", "Firo (historical fork switch)"),
  ("verthash", "Vertcoin"), ("ton", "TON (documented)"),
  ("kas", "Kaspa"), ("karlsen", "Karlsen"), ("pyrin", "Pyrin"),
  ("ironfish", "Iron Fish (old algorithm)"), ("alph", "Alephium"),
  ("nimiq", "Nimiq"), ("lyra2z", "Lyra2z"), ("phi2", "Phi2"),
  ("lyra2rev3", "Lyra2REv3"), ("x16r", "X16R"),
  ("x16rv2", "X16Rv2"), ("x16s", "X16S"), ("x16rt", "X16RT"),
  ("mtp", "MTP (historical Firo)"), ("cuckatoo31_grin", "Grin Cuckatoo31"),
  ("cuckarood29_grin", "Grin Cuckarood29"), ("cnv8", "CryptoNight v8"),
  ("cnr", "CryptoNight R (old Monero)"), ("cnv8_half", "CryptoNight v8 half"),
  ("cnv8_dbl", "CryptoNight v8 double"), ("cnv8_rwz", "CryptoNight v8 RWZ"),
  ("cnv8_trtl", "CryptoNight v8 turtle"), ("cnv8_upx2", "CryptoNight v8 UPX2"),
  ("cn_heavy", "CryptoNight heavy"), ("cn_haven", "CryptoNight Haven"),
  ("cn_saber", "CryptoNight Saber"), ("cn_conceal", "CryptoNight Conceal"),
  ("trtl_chukwa", "Chukwa-512"), ("trtl_chukwa2", "Chukwa-1024")
]

type LaunchConfig* = object
  program*, error*: string
  args*: seq[string]

proc makeLaunchConfig*(executable: string; algorithm: int;
                       pool, user, password: string; benchmark: bool): LaunchConfig =
  let program = executable.strip()
  let url = pool.strip()
  let username = user.strip()
  if program.len == 0:
    result.error = "Select the Team Red Miner executable."
  elif algorithm < 0 or algorithm >= algorithms.len:
    result.error = "Select an algorithm."
  elif not benchmark and
      (not (url.startsWith("stratum+tcp://") or url.startsWith("stratum+ssl://")) or
       url.split("://", 1)[1].len == 0):
    result.error = "Enter a pool URL with a host after stratum+tcp:// or stratum+ssl://."
  elif not benchmark and username.len == 0:
    result.error = "Enter the wallet address or pool username."
  else:
    result.program = if DirSep in program or AltSep in program: absolutePath(program) else: program
    result.args = @["-a", algorithms[algorithm][0], "--disable_colors"]
    if benchmark:
      result.args.add("--benchmark")
    else:
      result.args.add(@["-o", url, "-u", username, "-p", password])
