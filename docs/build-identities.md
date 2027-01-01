# Disc and executable identities

Each regional release supplies two on-disc Emotion Engine program files — the boot ELF and the
compressed `CORE.GT3` container — one separately derived initialized flat CORE image placed at EE
address `0x00100000` when the loader unpacks and copies `CORE.GT3`, and 16 on-disc IOP relocatable
`.IRX` modules (`48` disc `.IRX` slots across all three regions, reducing to `23` unique regional
binaries). Together, the tree pins all `29` unique executables covering all `54` retail disc
executables.

Boot-ELF digests cover the entire stripped ELF file including section headers and `.shstrtab`.
Loaded CORE digests cover the exact initialized extent from `0x00100000` through the end of
initialized data, excluding the post-file alignment gap and zero-initialized BSS (see
[program map](program-map.md#address-ranges-and-post-file-gaps)). IOP `.IRX` digests cover the
entire `ET_MIPS_IOP` relocatable module file on disc.

In the target configuration, all 29 target executable digests (6 EE + 23 unique IOP `.IRX`), the
EE and IOP compiler and assembler digests, the four EE Tool Chain 2.0 archive digests and the
North American ISO digest are directly pinned. The Japanese and European ISO digests and the three
packed `CORE.GT3` disc-file digests below are retained as inventory entries pending independent
whole-media verification.

## North America v1.10 · PBPX-95503

| Artifact | Class | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| Retail disc ISO | Pinned media | 3,878,649,856 | `0946bb943a766d0afe057fbff5aa96132b16a797f3e3edc985a3b6d2f3afee0e` |
| `PBPX_955.03` | On-disc boot ELF (target) | 274,836 | `00a9bec4b54ff2557c3f362de935d4416456f6a979bcd15db94ca500720c7d3b` |
| `CORE.GT3` on disc | On-disc compressed container (inventory) | 887,311 | `fdcea2aa43231873592adee0fb96499f2e40979e0269191af1eafcf95da12b0b` |
| Loaded `CORE_US` image | Derived flat image at `0x00100000` (target) | 2,437,603 | `e7a00af1e924711e2441c9c0c00ad3a1f4b3f8b251cafac644a94d059abf3645` |

## Japan v1.01 · SCPS-15009

| Artifact | Class | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| Retail disc ISO | Media (inventory) | 2,541,748,224 | `39f17e555e0eb4b5b4f211cb513f7cfc5e0f2cf11ac2ec9a3ec5159dea76c330` |
| `SCPS_150.09` | On-disc boot ELF (target) | 276,244 | `1e062b6f1a304f3920c259216841bd59de59187ff999b2ab2cdee89e7651eca2` |
| `CORE.GT3` on disc | On-disc compressed container (inventory) | 880,555 | `d37e92a6c306364c59befe6cdc98dd32c801aaf2d1fa827de718ab29327e7b1a` |
| Loaded `CORE_JP` image | Derived flat image at `0x00100000` (target) | 2,413,379 | `c6751d29f32ba9f87372fd75b54573c1f9686727e423375ea01ed1de6dd98536` |

## Europe v2.00 · SCES-50294

| Artifact | Class | Bytes | SHA-256 |
| --- | --- | ---: | --- |
| Retail disc ISO | Media (inventory) | 3,687,022,592 | `2ff5163568790d302a15b3e283cb710514d71ddc0caf6fefd8f887b0120f21b7` |
| `SCES_502.94` | On-disc boot ELF (target) | 273,172 | `1d3a9010cda8f7b483b376ae6cfe08192f966246bfe2447024c1112f4219d8ee` |
| `CORE.GT3` on disc | On-disc compressed container (inventory) | 889,927 | `95dc8d13f90e4c0f2a5cfc32eb50d9fd41393ae2bd31bf12e9b00635466008be` |
| Loaded `CORE_EU` image | Derived flat image at `0x00100000` (target) | 2,444,163 | `5c685f61acc0033003ca70ea3d5bcf87e86d0b61a4ebbb99c1376596a0649ade` |

## IOP relocatable modules (.IRX)

All 16 on-disc `.IRX` modules are identical between North America v1.10 and Europe v2.00. Nine
modules are byte-identical across all three releases (US, Japan and Europe); seven modules diverge
in Japan v1.01 and carry distinct Japanese binaries (`23` unique binaries covering all `48` disc
`.IRX` slots).

| Module | Owner / role | Releases | Bytes | SHA-256 |
| --- | --- | --- | ---: | --- |
| `ILINK.IRX` | Sony i.LINK / IEEE 1394 bus driver (`v0x020d`) | US, EU | 141,493 | `d4e054ecfc8c5ea0b6647f2674455ec0592b65456a3b70d25baef4db084d5cd4` |
| `ILINK.IRX` (`ILINK_JP`) | Sony i.LINK / IEEE 1394 bus driver (`v0x020b`) | JP | 143,077 | `deb1d1e14c2d942d2a3d970cb97c950a87ee15c1a8dc9dcf79fa627128e07da1` |
| `MCMAN.IRX` | Sony memory card manager | US, EU | 89,685 | `0974d5f7a319b68ef6aff3db71b6f0fe0fa9fa41e35270ffa69782601be0b63f` |
| `MCMAN.IRX` (`MCMAN_JP`) | Sony memory card manager | JP | 89,685 | `dc42c122fc4a6afea7f7405717dd8b3b2b01654e259a38c3abc1f461c7b34749` |
| `PADMAN.IRX` | Sony DualShock 2 controller driver | US, JP, EU | 43,861 | `10120230a66017c200c5ce8e4b9f11c42ffb240bc2df9d194e5d2624625df5d7` |
| `USBD.IRX` | Sony OHCI USB host controller driver | US, EU | 30,477 | `f3efe8154f3b785bb974f4993a3dc9c9242441ed6d2eed30a64143a9b6830265` |
| `USBD.IRX` (`USBD_JP`) | Sony OHCI USB host controller driver | JP | 30,413 | `b369c4383e58167c15dd6fd80d90f36de4aa293e4b4fb18ca4c6ca9d2ec5a1da` |
| `LIBSD.IRX` | Sony SPU2 sound device library | US, JP, EU | 26,285 | `17b208de116e4cf13dc95d624ab6d0b3aac7440b5f863c1a2bf73e1a3924d721` |
| `PDISPU2.IRX` | Polyphony Digital SPU2 audio manager | US, EU | 19,573 | `64dbe3eccc32f18bdcd53a7c621bf5d0c962659a85d0141d82c2ddeb502139f1` |
| `PDISPU2.IRX` (`PDISPU2_JP`) | Polyphony Digital SPU2 audio manager | JP | 19,557 | `fc00e40ce09e85359b5cf31c85bab3e0f8dfb58a64558c23751e4a2478d8f92b` |
| `PDIUSB.IRX` | Polyphony Digital USB wheel driver | US, EU | 18,373 | `19cd22589d3794f3597f3605d2d86c7eaf486ae8cb20ac4ed0943d21363ae6d6` |
| `PDIUSB.IRX` (`PDIUSB_JP`) | Polyphony Digital USB wheel driver | JP | 18,373 | `7e0f9ffd5b6ead2fd320acbf79e729a8530d8d469170e59b013a8cec6d96f38c` |
| `PDISTR.IRX` | Polyphony Digital audio and MPEG streaming service | US, EU | 15,973 | `5fbc910a9a5e266ac348182c4583207b8c2c771d04fbf87cb0abffee3ef2d191` |
| `PDISTR.IRX` (`PDISTR_JP`) | Polyphony Digital audio and MPEG streaming service | JP | 15,757 | `34245c35aada59b4f99a1072a6e4d85881242d17bd8de7beb0ce5710c9de0ed9` |
| `PDI1394.IRX` | Polyphony Digital i.LINK network driver | US, JP, EU | 13,945 | `72036438c02856ee2d3a6d01fbc4149b9be2fc3a52abb435717792193c421f3f` |
| `LIBPDI.IRX` | Polyphony Digital IOP foundation library | US, JP, EU | 13,801 | `6797023b2dc5d59562254d764e1f1b86391518ff9c8f5c999110a06262b3ad6c` |
| `MTAPMAN.IRX` | Sony multitap manager | US, JP, EU | 11,013 | `38cf336a18766d6fe2300939c720a2351871a42d756832ca1c8662b864ea47c4` |
| `PDICDVD.IRX` | Polyphony Digital CD/DVD streaming manager | US, JP, EU | 7,329 | `612fd3462759da91814d007c5fb802ccac018fe9697c131da94fa98727543fbf` |
| `MCSERV.IRX` | Sony memory card SIF RPC server | US, EU | 6,841 | `6957f60bd5aa8500bcfa1a7cffb30bcf1b1d8daf03f86f7826e8f8a340834356` |
| `MCSERV.IRX` (`MCSERV_JP`) | Sony memory card SIF RPC server | JP | 6,841 | `ebe311d2dcb8593676121000eea4d918673ea5802444655a049aee201dfdc47b` |
| `SIO2MAN.IRX` | Sony SIO2 serial I/O manager | US, JP, EU | 6,161 | `4e12becc4fe5c6e9cf082417ed70eb7b9b521ed9ee122f73ef2b1478f06494d6` |
| `MEM2MB.IRX` | Sony TOOL 2 MB IOP memory limit driver | US, JP, EU | 1,425 | `9090ccf7032300e06536bbc664fa07af69a14019041a4c1bb942ef1f70e80d6e` |
| `MEMCLEAR.IRX` | Polyphony Digital IOP memory clearer | US, JP, EU | 1,185 | `cf927defb09ae37fc9c603b2f0f58d156317c471930f80a37460cf7828786d65` |

## Extracted retail content

The content manifest pins the remaining binary media payloads extracted from the six retail EE
executables and included by source units during compilation. The shared VU0 (`920` bytes,
`f40e75cbaf66031bee6f8285b61d5bef3bd129ff1323efb39c33bfff3ec674c0`) and VU1 (`15,784` bytes,
`f3be431ef5e6b8db9dc58bfc35c81e439fa185da1f98709156590c4fbd520e34`) microprograms are assembled
directly from reviewed `.vsm` assembly source in
[`src/shared/vu0_microcode.vsm`](../src/shared/vu0_microcode.vsm) and
[`src/shared/vu1_microcode.vsm`](../src/shared/vu1_microcode.vsm) rather than extracted from retail
executables. Likewise, the `libkernl` Timer 3 alarm kernel patch payloads (`0x80076000`, 1,856
bytes; `0x00082000`, 32 bytes) are assembled directly from reviewed R5900 assembly source in
[`src/core/lib/libkernl/kpatch_alarm.S`](../src/core/lib/libkernl/kpatch_alarm.S). The 16 IOP `.IRX`
modules require zero extracted retail binary payloads.

| Asset ID | Owning source unit | Programs | Bytes | SHA-256 |
| --- | --- | --- | ---: | --- |
| `startup_image_us` | `src/loader/startup_image.cpp` | `PBPX` | 48,475 | `f10c3f064391d68d1a1bffa59baf15125353980b2cb73982effa0904a626de80` |
| `startup_image_jp` | `src/loader/startup_image.cpp` | `SCPS` | 49,371 | `1bff0dac501c701a012041332694b469fbb99abe0bc633edacba744f2f203872` |
| `startup_image_eu` | `src/loader/startup_image.cpp` | `SCES` | 46,774 | `0fbd506e9fe128da165cf33371a2c3a1d1cfcec6b5072e1fab368cc615b6c5b8` |
| `envmap_model` | `src/core/camera/envmap_render.cpp` | `CORE_US`, `CORE_JP`, `CORE_EU` | 11,504 | `7651b8f953c789a6db0d3924ea44721f70d7c8d838c88de2301a63937e5e7add` |

## Tool Chain 2.0 binaries and reference archives

The EE C and C++ drivers share the Sony DTL-S13010 `ee-gcc` compiler driver ELF (179,540 bytes;
staged as `ee-gcc.bin` beside a Linux `ld-2.3.6.so` launcher script on modern hosts), while `ee-as`
is checked independently. All 16 IOP `.IRX` modules build under the paired Sony DTL-S13010 Tool
Chain 2.0 `iop-gcc 2.8.1` compiler and `iop-as` assembler. The four EE Tool Chain 2.0 static
archives below are reference libraries used for comparison and archive resolution; listing a
reference archive does not establish which individual members each executable links.

| File | Role | SHA-256 |
| --- | --- | --- |
| `ee-gcc` / `ee-gcc.bin` (DTL-S13010, `2.9-ee-991111-01`, 179,540 B ELF) | EE C and C++ compiler driver ELF | `6a62eab1ed09fb36e14d2b11e3aa60e9fb659fc11789d983d6b37504a85a673e` |
| `ee-as` (Tool Chain 2.0) | R5900 assembler | `cb909465e826106e8ad11f11bb201476a0b64a5012829cd2a440ca3eaf732a03` |
| `iop-gcc` (DTL-S13010, `2.8.1`) | IOP MIPS I R3000A C compiler driver | `dc6d434b0683035cd5b1f8df6ed0746bfba57b59fd44a04dc8044c83112e8686` |
| `iop-as` (Tool Chain 2.0) | MIPS I R3000A assembler | `1886a69827cd1f6aaef4b2514def6ee8e1c7a0725dd076851d519e8028531243` |
| `libgcc.a` | EE reference archive | `8e7b39e41372e1692e0e0e2675614d47314d27f54d2da0bbd26e8e27bad60667` |
| `libstdc++.a` | EE reference archive | `4a0e3874e6a7794a5bf2f6a70a354ebdba4c8dced6be1c151242421c3487d62a` |
| `libc.a` | EE reference archive | `f0f49fa28d9f9229cd3986caa9d6e02a3604c3a3c36877339eee986153de34e8` |
| `libm.a` | EE reference archive | `fa0426ebc066cbebce42431e9017cb294b67c782597808090dacaeb06f315c4f` |
