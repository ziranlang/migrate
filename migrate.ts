import { parseJson } from "ziran";
import { service } from "ziran/host";

/*
 * Data from an app's earlier version, to carry over once. `readEarlier`
 * returns a text file below that version's data folder, or undefined when it
 * is missing or cannot be read.
 *
 *   const language = readEarlier("jungle", "language.txt");
 */

const host = service("migrate");

/** LATIN1 reads each byte as one character (U+0000 to U+00FF). */
export function readEarlier(
  folder: string,
  path: string,
  latin1 = false
): string | undefined {
  const reply = host(
    JSON.stringify({ op: "read", folder: folder, path: path, latin1: latin1 })
  );
  if (reply === undefined) {
    return undefined;
  }
  const parsed = parseJson(reply);
  if (!parsed.ok || typeof parsed.value !== "object" || parsed.value === null) {
    return undefined;
  }
  const value = parsed.value as Record<string, unknown>;
  return typeof value.text === "string" ? value.text : undefined;
}
