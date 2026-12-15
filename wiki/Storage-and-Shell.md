# SQUARE Storage and Shell

## Storage status

The current storage path uses ATA PIO and is being integrated with A2FS.

Current documented behavior:

- Basic ATA PIO initialization.
- Primary IDE master detection/initialization.
- A2FS on-disk code and an in-progress kernel filesystem driver.
- Host-side A2FS formatting and inspection tools.
- Shell commands to inspect A2FS status and request mount/unmount.

Partition discovery and automatic filesystem mounting are not currently part of the boot sequence.

## A2FS format

A2FS is the native filesystem format shared by ATL2S editions. The current 1.0 draft specifies:

- 4096-byte blocks and 64-bit physical block addresses.
- Inode-based files and directories.
- Hybrid extent allocation.
- UTF-8, case-preserving names up to 255 bytes.
- CRC32C superblock checksums and a backup superblock.
- No journaling in version 1.0; journaling remains a possible future feature.

A2FS is a prototype. Keep the format implementation, host utilities, and kernel driver synchronized.

FAT32 is a separate planned filesystem driver. It is not implemented merely because the system has a filesystem abstraction.

## Shell commands

The current shell documents:

| Command | Purpose |
|---|---|
| `help` | List commands |
| `about`, `version` | Edition and version information |
| `clear` | Clear VGA text console |
| `echo TEXT` | Print text |
| `pwd`, `ls [PATH]`, `cd PATH` | Directory navigation |
| `mkdir PATH` | Create a directory |
| `rmdir PATH` | Remove an empty directory |
| `rmfil PATH` | Remove a file |
| `read PATH` | Read a file |
| `write PATH TEXT` | Create or overwrite a file |
| `a2fs` | Show A2FS status |
| `a2fs mount` | Mount A2FS from the available ATA device |
| `a2fs unmount` | Unmount A2FS |
| `halt` | Halt the system |
| `reboot` | Request reboot through the legacy keyboard controller |

Filesystem commands require a mounted A2FS volume. The shell and filesystem are early implementations with fixed-size buffers and other development constraints.

## Testing

Use disposable disk images. Test mount behavior, directory operations, file creation, readback, replacement, and removal independently. Do not treat successful host-side image modification as proof that the kernel driver handles the same image correctly.
