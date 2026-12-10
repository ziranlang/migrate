import { native, service } from "ziran";

/*
 * Data from an app's earlier version, to carry over once. `readEarlier`
 * returns a text file below that version's data folder, or undefined when it
 * is missing or cannot be read.
 *
 *   const language = readEarlier("jungle", "language.txt");
 */

const host = service("migrate");
const read: (
  transport: (request: string) => string | undefined,
  folder: string,
  path: string,
  latin1: boolean
) => string | undefined = native("migrate.readEarlier");

/** LATIN1 reads each byte as one character (U+0000 to U+00FF). */
export function readEarlier(
  folder: string,
  path: string,
  latin1 = false
): string | undefined {
  return read(host, folder, path, latin1);
}
