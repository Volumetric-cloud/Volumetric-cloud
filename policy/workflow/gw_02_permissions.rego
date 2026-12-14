# GW-02: permissions staat expliciet op workflowniveau en is niet write-all.
#
# Toets (catalog.csv): op workflowniveau staat een permissions-sleutel en die is niet write-all.
# read-all, {} of een lijst per scope zijn conform; permissions alleen op jobniveau is niet genoeg.
package workflow

import rego.v1

deny contains msg if {
	not "permissions" in object.keys(input)
	msg := sprintf("GW-02: geen permissions op workflowniveau %s", [workflow_plek_bestand])
}

deny contains msg if {
	input.permissions == "write-all"
	msg := sprintf("GW-02: permissions staat op write-all %s", [workflow_plek(["permissions"])])
}
