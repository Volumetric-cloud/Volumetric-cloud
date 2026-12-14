package compose

import rego.v1

test_plek_path if {
	compose_plek(["services", "web", "ports[0]"]) == "[plek: services.web.ports[0]]"
}

test_setting_plek_key_present if {
	compose_setting_plek("web", {"cap_drop": ["NET_RAW"]}, "cap_drop") == "[plek: services.web.cap_drop]"
}

test_setting_plek_key_missing if {
	compose_setting_plek("web", {"image": "nginx:1.27"}, "cap_drop") == "[plek: services.web]"
}
