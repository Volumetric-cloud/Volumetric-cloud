# DC-01: geen mount van /var/run/docker.sock.
#
# Toets (catalog.csv): geen volume van een service met /var/run/docker.sock als bron,
# in korte of lange schrijfwijze.
#   kort:  - /var/run/docker.sock:/var/run/docker.sock      bron = deel vóór de eerste ":"
#   lang:  - type: bind
#            source: /var/run/docker.sock
package compose

import rego.v1

dc01_socket := "/var/run/docker.sock"

dc01_source(volume) := split(volume, ":")[0] if is_string(volume)

dc01_source(volume) := volume.source if is_object(volume)

deny contains msg if {
	some name, service in compose_services
	not compose_waived(name, "DC-01")
	some n, volume in object.get(service, "volumes", [])
	dc01_source(volume) == dc01_socket
	msg := sprintf("DC-01: service %q mount de Docker-socket %s", [name, compose_plek(["services", name, sprintf("volumes[%d]", [n])])])
}
