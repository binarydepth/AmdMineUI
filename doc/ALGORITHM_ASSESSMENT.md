# Algorithm assessment

This inventory covers every `-a` value in the bundled Team Red Miner 0.10.21
`USAGE.txt`. These are **historical miner documentation mappings**, not a
verification that a coin, pool, or network still uses the algorithm. Forks,
proof-of-work changes, delistings, and discontinued networks can make a mapping
obsolete. Verify the current network and pool before mining. The launcher
exposes all listed algorithm IDs but does not claim that they are profitable,
operational, or compatible with your hardware.

| Miner `-a` value | Documented coin or assessment |
| --- | --- |
| `autolykos2` | **Ergo (ERG)**. The Ergo choice; not a generic alias for other algorithms. |
| `ethash` | Ethash coins; the usage lists ETH and ETP historically. Do not assume present-day Ethereum is mineable. |
| `etchash` | Ethereum Classic (ETC); alias for Ethash with the Etchash variant. |
| `kawpow` | Ravencoin (RVN). |
| `abel` | Abel. |
| `fishhash` | Iron Fish, described as its newer algorithm in the bundled usage. |
| `firopow` | Firo. |
| `mtp_firopow` | Historical Firo fork-switch mode, tied to the October 2021 fork; not a general current preset. |
| `verthash` | Vertcoin (VTC); requires algorithm-specific data, see `VERTHASH_TUNING.txt`. |
| `ton` | TON, as documented; check current network and pool support. |
| `kas` | Kaspa (KAS). |
| `karlsen` | Karlsen. |
| `pyrin` | Pyrin. |
| `ironfish` | Iron Fish's **old** algorithm, not the `fishhash` algorithm. |
| `alph` | Alephium (ALPH). |
| `nimiq` | Nimiq. |
| `lyra2z` | No coin identified in the bundled usage; algorithm-only choice. |
| `phi2` | LUX and Argoneum, historically. |
| `lyra2rev3` | No coin identified in the bundled usage; algorithm-only choice. |
| `x16r` | No coin identified in the bundled usage; algorithm-only choice. |
| `x16rv2` | No coin identified in the bundled usage; algorithm-only choice. |
| `x16s` | PGN and XSH, historically. |
| `x16rt` | GIN, historically. |
| `mtp` | Zcoin/Firo before its FiroPoW fork; historical. |
| `cuckatoo31_grin` | Grin, Cuckatoo31. |
| `cuckarood29_grin` | Grin, Cuckarood29. |
| `cnv8` | CryptoNight v8; no coin identified in the bundled usage. |
| `cnr` | Old Monero algorithm; not current Monero. |
| `cnv8_half` | Stellite and Masari, historically. |
| `cnv8_dbl` | X-Cash, historically. |
| `cnv8_rwz` | Graft, historically. |
| `cnv8_trtl` | Old TurtleCoin and Loki, historically. |
| `cnv8_upx2` | uPlexa, historically. |
| `cn_heavy` | Classic CryptoNight heavy; no coin identified in the bundled usage. |
| `cn_haven` | Haven, historically. |
| `cn_saber` | BitTube, historically. |
| `cn_conceal` | Conceal, historically. |
| `trtl_chukwa` | TurtleCoin, Chukwa-512, historically. |
| `trtl_chukwa2` | TurtleCoin, Chukwa-1024, historically. |

## Ergo combinations and limitations

For **single-coin Ergo**, select `autolykos2`. The bundled
`DUAL_ERGO_MINING.txt` documents Autolykos2 dual mining with Kaspa (`--kas`),
old-algorithm Iron Fish (`--iron`), or Alephium (`--alph`); it also describes
adding ZIL as a third, switching workload. Its older sentence calling Kaspa the
only supported dual algorithm predates the subsequent Iron Fish and Alephium
updates. These combinations require separate pool configuration and can increase
power draw. They are **not configured by the launcher**; consult that guide and
`USAGE.txt` before using the miner directly.

The README's GPU compatibility table and fee table apply to the bundled miner
version and must be checked for the specific GPU and driver. They contain
ambiguities: KawPow has contradictory Navi30 rows, and FishHash's fee table
mentions Polaris while the compatibility table says Polaris is unsupported.
Do not treat either conflict as a confirmed compatibility claim. The FPGA table
lists only Ethash, Kaspa, Iron Fish and Alephium; it does not list Autolykos2.
Algorithm-specific requirements (for example Verthash data and DAG memory)
also apply. Some historical modes may not benchmark or run on a given device.
