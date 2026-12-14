# DC-12: geen geheimen in environment (naamheuristiek; een verwijzing als ${NAAM} telt niet).
#
# Toets (catalog.csv): geen variabele in environment (lijst- of mapschrijfwijze) waarvan de naam,
# hoofdletterongevoelig, PASSWORD, SECRET, TOKEN, API_KEY of WEBHOOK bevat en waarvan de waarde
# in het bestand staat. Conform is een lege waarde of alleen een verwijzing: $NAAM, ${NAAM} of
# ${NAAM:?melding}. Een verwijzing met een standaardwaarde (${NAAM:-waarde} of ${NAAM-waarde})
# telt als overtreding, want de waarde staat dan alsnog in het bestand. env_file valt erbuiten.
#
# Het bericht noemt de waarde nooit, zodat een echt geheim niet in de CI-log terechtkomt.
package compose

import rego.v1

dc12_secret_words := {"PASSWORD", "SECRET", "TOKEN", "API_KEY", "WEBHOOK"}

# Alle variabelen uit environment, elk als [service, naam, waarde, plek].
# Mapschrijfwijze:   environment: {DB_PASSWORD: geheim}
dc12_variables contains [name, var_name, value, plek] if {
	some name, service in compose_services
	is_object(service.environment)
	some var_name, raw_value in service.environment
	value := dc12_text(raw_value)
	plek := compose_plek(["services", name, "environment", var_name])
}

# Lijstschrijfwijze:  environment: ["DB_PASSWORD=geheim"]; zonder "=" is de waarde leeg.
dc12_variables contains [name, var_name, value, plek] if {
	some name, service in compose_services
	is_array(service.environment)
	some n, item in service.environment
	var_name := split(item, "=")[0]
	value := dc12_list_value(item)
	plek := compose_plek(["services", name, sprintf("environment[%d]", [n])])
}

# Een waarde als tekst; leeg (null) wordt "". Een getal als 12345 wordt "12345".
dc12_text(raw_value) := "" if raw_value == null

dc12_text(raw_value) := sprintf("%v", [raw_value]) if raw_value != null

# Het deel na de eerste "=", of "" als er geen "=" is.
dc12_list_value(item) := substring(item, indexof(item, "=") + 1, -1) if contains(item, "=")

dc12_list_value(item) := "" if not contains(item, "=")

dc12_looks_secret(var_name) if {
	some word in dc12_secret_words
	contains(upper(var_name), word)
}

# Alleen een verwijzing, zonder standaardwaarde: $NAAM, ${NAAM}, ${NAAM:?melding} of ${NAAM?melding}.
dc12_only_reference(value) if regex.match(`^\$[A-Za-z_][A-Za-z0-9_]*$`, value)

dc12_only_reference(value) if regex.match(`^\$\{[A-Za-z_][A-Za-z0-9_]*(:?\?[^}]*)?\}$`, value)

deny contains msg if {
	some variable in dc12_variables
	[name, var_name, value, plek] := variable
	not compose_waived(name, "DC-12")
	dc12_looks_secret(var_name)
	value != ""
	not dc12_only_reference(value)
	msg := sprintf("DC-12: variabele %q van service %q heeft een waarde in het bestand %s", [var_name, name, plek])
}
