# Migrate

Carries over data from an app's earlier version, which kept its files in its
own data folder before the app moved to Ziran. `readEarlier(folder, path)`
returns one text file from that folder, or `undefined` when it is missing or
cannot be read:

```ts
import { readEarlier } from "../../modules/migrate/migrate";

const saved = readEarlier("jungle", "games/jungle.paint/working.txt");
```

The folder is a single plain name and the path is relative, of plain parts:
no absolute paths, backslashes, control characters, or `.` and `..` parts.
The path must lead directly to a regular file within the earlier data folder.
Files are read whole, up to 16 MiB, as UTF-8. Pass `latin1` to read each
byte as one character instead. Read the old data once, store it with
`writeData`, and record that the migration is done.

On Linux the native `migrate` service reads below `$XDG_DATA_HOME/FOLDER`,
otherwise `~/.local/share/FOLDER`. Android registers the same reader. The
browser explicitly leaves this service unbound because an origin cannot read
the earlier native installation's private files. `readEarlier` returns
`undefined` on that host.
