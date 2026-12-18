# DC-07: gepubliceerde poorten zijn gebonden aan 127.0.0.1.
#
# Toets (catalog.csv): elke gepubliceerde poort is gebonden aan 127.0.0.1: korte schrijfwijze
# 127.0.0.1:<host>:<container>, lange schrijfwijze met host_ip: 127.0.0.1. Een poort zonder
# IP-adres telt als overtreding.
package compose

import rego.v1

dc07_bound_to_localhost(port) if {
	is_string(port)
	startswith(port, "127.0.0.1:")
}

dc07_bound_to_localhost(port) if {
	is_object(port)
	port.host_ip == "127.0.0.1"
}

# Elke andere poort telt als overtreding: "8080:8080", "0.0.0.0:8080:8080", een getal als 8080,
# of de lange schrijfwijze zonder host_ip.
deny contains msg if {
	some name, service in compose_services
	not compose_waived(name, "DC-07")
	some n, port in object.get(service, "ports", [])
	not dc07_bound_to_localhost(port)
	msg := sprintf("DC-07: poort %v van service %q is niet gebonden aan 127.0.0.1 %s", [port, name, compose_plek(["services", name, sprintf("ports[%d]", [n])])])
}
