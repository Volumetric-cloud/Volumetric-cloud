# Hulpregels voor alle compose-policies.
#
# Conftest geeft bij YAML geen regelnummers mee. Daarom eindigt elk bericht met de plek als
# pad in de YAML, bijvoorbeeld [plek: services.db.image] of [plek: services.web.ports[0]].
# Ontbreekt een instelling bij een service, dan is de plek de service zelf: [plek: services.db].
# In fase 4 zet een script de plek om naar een regelnummer.
package compose

import rego.v1

# Alle services als naam -> instellingen.
compose_services := object.get(input, "services", {})

# De plek van een pad, bijvoorbeeld ["services", "db", "image"] -> "[plek: services.db.image]".
# Een item in een lijst schrijf je als "ports[0]".
compose_plek(parts) := sprintf("[plek: %s]", [concat(".", parts)])

# De plek van een instelling die er niet goed staat: de sleutel als hij bestaat, anders de service.
compose_setting_plek(name, service, key) := compose_plek(["services", name, key]) if {
	key in object.keys(service)
}

compose_setting_plek(name, service, key) := compose_plek(["services", name]) if {
	not key in object.keys(service)
}
