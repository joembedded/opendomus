# OpenDomus BLAKE2s console

**OpenDomus V0.2 · 30.12.2026** · © 2026 [OpenDomus.de](https://OpenDomus.de) · [MIT License](../../ausgangsbasis/opendomus-od-bus/LICENSE)

[blake2s_console.c](blake2s_console.c) computes an unkeyed [BLAKE2s digest](https://www.rfc-editor.org/rfc/rfc7693) using only the C17 standard library. Run the following commands from `code/tests`.

## Build

### Local Windows build in PowerShell

In a regular PowerShell session, load the Visual Studio 2022 Community environment once before running `cl`. This sets the compiler, header and library paths for the current session. Adjust the paths below if your installation or checkout is elsewhere.

```powershell
Set-Location 'C:\html\wrk\jpiot\opendomus\code\tests'
& "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64 -SkipAutomaticLocation
cl /TC /std:c17 /W4 /O2 /MT blake2s_console.c
.\blake2s_console.exe abc 32
```

`-SkipAutomaticLocation` keeps PowerShell in the source directory. Compare the HEX and BASE64 values with [Check the build](#check-the-build).

### Windows developer command prompt

In the **x64 Native Tools Command Prompt for Visual Studio** on Windows, run

```bat
cl /TC /std:c17 /W4 /O2 /MT blake2s_console.c
```

This produces `blake2s_console.exe` with the C runtime linked statically.

### GCC and Clang

For GCC on Linux or MinGW on Windows, run the command below. For Clang, replace `gcc` with `clang`.

```sh
gcc -std=c17 -Wall -Wextra -O2 blake2s_console.c -o blake2s_console
```

## Run

```text
blake2s_console <text> <digest_bytes>
```

Pass the text as one argument. The program hashes the bytes it receives, including any spaces inside quotes. It adds no newline. Choose **1–32 bytes** for BLAKE2s or **2–16 bytes** for an OD-Bus tag. The length is a BLAKE2s parameter. Shortening a 32-byte result gives a different value.

The program writes its version, release date, project URL and license to standard error. On success it prints three lines to standard output and exits with code 0.

1. Input text and digest length in bytes.
2. Lowercase hexadecimal.
3. [Standard Base64](https://www.rfc-editor.org/rfc/rfc4648#section-4) of the same raw digest bytes, using `+` and `/` and omitting all trailing `=` padding.

Invalid arguments produce a message on standard error and exit code 1.

### Windows PowerShell

**Use single quotes (`'`) around OD-Bus input in PowerShell.** With double quotes, PowerShell expands `$?` to `True` or `False`, so `"$?I"` passes `TrueI` or `FalseI` to the program. On a German keyboard, press **Shift + #** to type a single quote.

```powershell
.\blake2s_console.exe '$?I' 3
.\blake2s_console.exe '$5X,FEED,123' 12
.\blake2s_console.exe '>1D0,21.4,42.1' 3
```

The first command hashes the three literal characters `$?I` and returns `f84cbf` in hex and `+Ey/` in Base64.

### Windows Command Prompt (cmd.exe)

```bat
blake2s_console.exe "$5X,FEED,123" 12
blake2s_console.exe ">1D0,21.4,42.1" 3
```

### Bash

```sh
./blake2s_console '$5X,FEED,123' 12
./blake2s_console '>1D0,21.4,42.1' 3
```

Keep the quotes as shown. They protect `>` from redirection and prevent variable expansion of `$` in PowerShell and Bash.

## OD-Bus examples

For commands that allow an omitted checksum, omit the entire `@` field in both directions. For example, a single sensor can answer `$?I<CR>` with `>3I0,Test-Sensor-ODB,V0.1<CR>`. A direct MAC request uses `#` followed by exactly 16 lowercase hex digits, as in `$#0123456789abcdefI<CR>`. The console is only needed when calculating a tag.

Hash the ASCII bytes starting with `$` or `>` and ending immediately before `@`. Exclude wake-up bytes, `@`, the tag and the carriage return. Append **only the value following `BASE64:`** after `@`. In the table, `<CR>` represents one byte (`0x0D`).

| Input | Bytes | HEX | BASE64 | Complete frame |
| --- | ---: | --- | --- | --- |
| `$?I` | 3 | `f84cbf` | `+Ey/` | `$?I@+Ey/<CR>` |
| `>3I0,Test-Sensor-ODB,V0.1` | 3 | `25dd8e` | `Jd2O` | `>3I0,Test-Sensor-ODB,V0.1@Jd2O<CR>` |
| `$5X,FEED,123` | 12 | `4b22f45927fde564d6cd6e56` | `SyL0WSf95WTWzW5W` | `$5X,FEED,123@SyL0WSf95WTWzW5W<CR>` |
| `>1D0,21.4,42.1` | 3 | `073a35` | `Bzo1` | `>1D0,21.4,42.1@Bzo1<CR>` |

We recommend 3 bytes for measurements and 12 bytes for actuator commands. These encode to exactly 4 and 16 Base64 characters, respectively, with no unused bits.

The [OD-Bus protocol draft (German)](../../ausgangsbasis/opendomus-od-bus/docs/od_bus_protocol_v0_1.md) defines the framing and minimum tag lengths. The console does not parse frames or enforce command-specific rules. An unkeyed digest can detect transmission errors but cannot authenticate the sender.

## Check the build

Run the [RFC 7693 Appendix B](https://www.rfc-editor.org/rfc/rfc7693#appendix-B) example in PowerShell.

```powershell
.\blake2s_console.exe abc 32
```

The last two lines show the RFC digest and its unpadded Base64 representation.

```text
HEX:    508c5e8c327c14e2e1a72ba34eeb452f37458b209ed63a294d999b4c86675982
BASE64: UIxejDJ8FOLhpyujTutFLzdFiyCe1jopTZmbTIZnWYI
```
