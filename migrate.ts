import { migrate_read_earlier } from "./client.c";

/*
 * Data from an app's earlier version, to carry over once. `readEarlier`
 * returns a text file below that version's data folder, or undefined when it
 * is missing or cannot be read.
 *
 *   const language = readEarlier("jungle", "language.txt");
 */

/** LATIN1 reads each byte as one character (U+0000 to U+00FF). */
export function readEarlier(
  folder: string,
  path: string,
  latin1 = false
): string | undefined {
  return migrate_read_earlier(folder, path, latin1) as string | undefined;
}
