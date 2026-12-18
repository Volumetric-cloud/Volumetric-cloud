# DF-04: COPY in plaats van ADD, behalve voor archieven.
#
# Toets (catalog.csv): geen ADD, behalve met een lokaal archief als bron (.tar, .tar.gz, .tgz,
# .tar.bz2, .tar.xz). ADD met een URL telt als overtreding.
#
# Input: Value is ["bron", ..., "doel"]; alle waarden behalve de laatste zijn bronnen.
# Opties als --chown staan in Flags, niet in Value.
package dockerfile

import rego.v1

df04_archive_extensions := [".tar", ".tar.gz", ".tgz", ".tar.bz2", ".tar.xz"]

df04_local_archive(source) if {
	not contains(source, "://")
	some extension in df04_archive_extensions
	endswith(lower(source), extension)
}

deny contains msg if {
	some i, instruction in input
	instruction.Cmd == "add"
	sources := array.slice(instruction.Value, 0, count(instruction.Value) - 1)
	some source in sources
	not df04_local_archive(source)
	msg := sprintf("DF-04: ADD met een bron die geen lokaal archief is; gebruik COPY %s", [dockerfile_plek(i)])
}
