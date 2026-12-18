# DC-06: geheugen- en cpu-limiet ingesteld.
#
# Toets (catalog.csv): elke service heeft een geheugen- én een cpu-limiet:
# deploy.resources.limits.memory en .cpus, of mem_limit en cpus.
# Elke limiet mag op een van beide plekken staan. Omdat een limiet op twee plekken kan staan,
# is de plek in het bericht de service.
package compose

import rego.v1

dc06_has_memory_limit(service) if service.deploy.resources.limits.memory != null

dc06_has_memory_limit(service) if service.mem_limit != null

dc06_has_cpu_limit(service) if service.deploy.resources.limits.cpus != null

dc06_has_cpu_limit(service) if service.cpus != null

deny contains msg if {
	some name, service in compose_services
	not compose_waived(name, "DC-06")
	not dc06_has_memory_limit(service)
	msg := sprintf("DC-06: service %q heeft geen geheugenlimiet %s", [name, compose_plek(["services", name])])
}

deny contains msg if {
	some name, service in compose_services
	not compose_waived(name, "DC-06")
	not dc06_has_cpu_limit(service)
	msg := sprintf("DC-06: service %q heeft geen cpu-limiet %s", [name, compose_plek(["services", name])])
}
