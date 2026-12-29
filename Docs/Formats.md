# Stored Formats

Every form that the tools of FxGrip, OfxGrip, and AEGrip store in a project or a file. A form never changes without a new version number, and a reader accepts every version that its library has written.

Source: FxGrip `496b2c9`, OfxGrip `fede742`, AEGrip `fdc90a5`.

`tests/formats/files/` holds files that each library wrote. `tests/formats/files.json` records what each library read from every file. `tests/formats/vectors.json` does the same for functions whose results must agree: curve tables, timecode, color matrices, sRGB, the URL list, particle random numbers, camera motion, and the multipole method. It has gradients and histogram levels for the C++ libraries only.

## 1. Results

- All shared functions give the same results, within the rounding of 32-bit numbers. The two exceptions are in the table.
- OfxGrip and AEGrip write the same bytes for every form except three: frame data, the inference cache, and presets.
- FxGrip's presets open in both C++ libraries, and OfxGrip's presets open in FxGrip.
- FxGrip's JPEG payloads open in both C++ libraries, and theirs open in FxGrip.

These differences exist today:

| Form | Difference | Effect |
| --- | --- | --- |
| Lossless image payloads | The C++ libraries filter the pixels first and store a filter byte. FxGrip compresses the plain pixels | Neither side reads the other's. No feature needs it today |
| Compression envelope | FxGrip's signature is `FxGz`, the C++ one is `OGz1`. Their LZ4 blocks differ too | Neither side reads the other's. No feature needs it today |
| Preset | AEGrip does not know the category, the thumbnail, and the preview | A preset that AEGrip opens and saves loses them |
| Preset | The C++ libraries write a Boolean value as the integer 1 or 0. FxGrip writes a Boolean | FxGrip reads both as the same number |
| Frame data | OfxGrip writes version 1 or 2, whichever is the smallest that fits. AEGrip knows only version 2 | AEGrip refuses OfxGrip's version 1. AEGrip has never written it |
| Inference cache | OfxGrip has version 1, AEGrip version 2 | Each ignores the other's files and computes the result again |
| Compressed image | AEGrip has one more depth, `UInt15` | OfxGrip has no such depth |
| Instance channel | FxGrip's messages have other names and keys than the C++ ones | The two channels do not talk to each other |
| sRGB below 0 | FxGrip continues the straight part of the curve. The C++ libraries mirror the curve | Other numbers for negative colors only |
| Luminance weights of Rec. 709 | FxGrip uses 0.2126, 0.7152, 0.0722. The C++ libraries compute them | Less than 0.00005 |

## 2. Notation

All numbers are little-endian.

| Name | Bytes |
| --- | --- |
| `u8`, `u16`, `u32`, `i32` | Whole numbers |
| `f32`, `f64` | IEEE 754 numbers |
| `str`, `bytes` | `u32` length, then the data. Text is UTF-8 |
| `[x]` | `u32` count, then each element |
| `rect` | Four `f64`: x1, y1, x2, y2 |
| `matrix` | Sixteen `f32`, column by column |
| `value` | `u8` kind, then its data |

Kinds of a `value`: 0 empty, 1 Boolean (`u8`), 2 integer (`i32`), 3 number (`f64`), 4 point (2 `f64`), 5 point (3 `f64`), 6 RGB (3 `f64`), 7 RGBA (4 `f64`), 8 `str`, 9 `bytes`.

## 3. Values

OfxGrip and AEGrip write and read these. FxGrip saves the same values as Cocoa archives, and a project never crosses between hosts.

Each form starts with its signature and a `u32` version, which is 1.

| Signature | Value | After the version |
| --- | --- | --- |
| `OGCS` | Curve set | [`str` key, `u8` domain, `u8` role, [`f64` x, `f64` y]] |
| `OGGR` | Gradient | [`f64` location, 4 `f64` color, `f64` midpoint] |
| `OGHL` | Histogram levels | Five channels of `f64`: black in, black out, white in, white out, gamma |
| `OGPD` | Path | `u8` closed, [7 `f64`, `u8` style] |
| `OGVD` | Value dictionary | `u8` locked, [`str` exempt path], node |
| `OGUW` | URL list | [`str`] |
| `OGPI` | Particle interaction | `u8` enabled, `u8` kind, 4 `f64`, `u8` accuracy |
| `OGOT` | Object tracker | See below |
| `OGSC` | Scene | See below |
| `OGBT` | Body transforms | [`str` name, `matrix`] |

- **Node of a dictionary:** `u8` kind. 0 is a `value`, 1 is [node], and 2 is [`str` key, node]. The depth is at most 64.
- **Object tracker:** `str` label, `u8` shape, `u8` behavior, `u8` resolution, `i32` smoothing, `u8` flags (1 includes the leading filters, 2 enabled), `rect` first box, 4 `u32` parameter numbers (lower left, upper right, center, angle), [`u32` anchor parameter], [`i32` frame, `rect`, `f64` rotation, `f64` confidence].
- **Scene:** `matrix` camera, 4 `f32` (focal length, sensor height, near, far), `u8` flags (1 previous camera, 2 next camera), a `matrix` for each flag, `f32` frame duration, `matrix` layer, [`u8` kind, 3 `f64` color, `f32` intensity, 3 `f32` position, 3 `f32` direction, `f32` cone angle, `f32` falloff angle].

## 4. Other binary forms

| Signature | Form | Version | Written by |
| --- | --- | --- | --- |
| `OGLE` | Entitlement of a license | `u16`, 1 | OfxGrip, AEGrip |
| `OGFD` | Frame data | `u16`, 1 or 2 | OfxGrip both, AEGrip 2 |
| `OGCI` | Compressed image | `u8`, 1 | OfxGrip, AEGrip |
| `OGIC` | Inference cache file, `<key>.ogic` | `u16`, 1 or 2 | OfxGrip 1, AEGrip 2 |
| `GFLT` | A plug-in's own type | `u16`, 1 | OfxGrip, AEGrip |
| `OGz1` | Compression envelope | `u8`, 1 | OfxGrip, AEGrip |
| `FxGz` | Compression envelope | `u8`, 1 | FxGrip |

- **Frame data:** `u16` reserved, `f64` frame duration, `str` instance, `u32` spill threshold, the header entries, the records. Version 1 counts header entries in a `u16` and frames in an `i32`. Version 2 uses a `u32`, and 64 bits for a frame, low half first.
- **Compressed image:** `i32` width, `i32` height, `u8` depth, `u8` components, `u8` codec, `f64` quality, `bytes` payload.
- **Inference cache:** a header of 80 bytes (version 1) or 81 bytes (version 2, with the channel order), then the pixels.
- **Own type:** `u16` version of the type, `bytes` payload, then the first 8 bytes of the SHA-256 of everything before them.
- **Envelope:** `u8` codec, 64 bits of the original length, then the compressed data. The header is 14 bytes.

| Number | Codec | Depth | Components |
| --- | --- | --- | --- |
| 0 | None | None | None |
| 1 | LZFSE | `UInt8` | RGBA |
| 2 | LZ4 | `UInt16` | RGB |
| 3 | Zlib | `Half` | Alpha |
| 4 | LZMA | `Float` | XY |
| 5 | JPEG | `UInt15` (AEGrip) | |
| 6 | HEIC | | |
| 7 | AVIF | | |

The codec numbers are the same in all three libraries.

### Image payloads

- **Lossless, C++:** `u8` filter, which is 1, then the compressed bytes. The filter takes the difference to the pixel on the left in each channel, then sorts the bytes by their place in the component. LZ4 is a plain block.
- **Lossless, FxGrip:** the compressed pixels. LZ4 has Apple's frame, which starts with `bv41`.
- **JPEG, HEIC, AVIF:** a binary property list with `d` (depth), `c` (color as an image file), and `a` (alpha as an image file). All three libraries share it.
- LZFSE exists on macOS only.

## 5. Files

| File | Contents | Libraries |
| --- | --- | --- |
| `<name>.fxpreset` | XML property list with the keys `FxFactoryPreset…` and `FxGripPreset…` | All three |
| `trial-<product>.json` | `productId`, and `firstRun` in ISO 8601 | OfxGrip, AEGrip |
| Entitlement as JSON | The fields of `OGLE` as text | OfxGrip, AEGrip |
| Instance channel | Property lists for an instance and a message | OfxGrip and AEGrip share keys. FxGrip has its own |

The instance channel is not a promise to old files. Its files live as long as the instances.

## 6. Not in this list

- Forms that belong to a host library, such as its instance state, its sequence data, and its parameter values. They stay there.
- FxGrip's Cocoa archives. FxGrip checks them with its own tests.
- HEIC and AVIF payloads, the trial record, and the instance channel have no test file yet.

## 7. Making the files again

`tests/formats/writers/make-files.py` builds small programs from committed sources of the libraries, and writes the files and both records. `--check` compares with the stored records and changes nothing. It needs a Mac, because FxGrip runs only there.
