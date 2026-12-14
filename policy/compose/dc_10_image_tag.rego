# DC-10: het image van een service heeft een tag die niet latest is.
#
# Toets (catalog.csv): elke service met image heeft een tag die niet latest is; een digest
# vervangt de tag niet. Een service met alleen build telt niet mee.
# Dezelfde toets als DF-02; de functie dc10_tag werkt net als df02_tag.
package compose

import rego.v1

# De tag van een image, of undefined als er geen tag is.
# "localhost:5000/nginx:1.27@sha256:..." geeft "1.27"; "localhost:5000/nginx" geeft niets.
dc10_tag(image) := tag if {
	without_digest := split(image, "@")[0]
	path_parts := split(without_digest, "/")
	last_part := path_parts[count(path_parts) - 1]
	name_and_tag := split(last_part, ":")
	count(name_and_tag) == 2
	tag := name_and_tag[1]
}

deny contains msg if {
	some name, service in compose_services
	not compose_waived(name, "DC-10")
	image := service.image
	not dc10_tag(image)
	msg := sprintf("DC-10: image %q van service %q heeft geen tag %s", [image, name, compose_plek(["services", name, "image"])])
}

deny contains msg if {
	some name, service in compose_services
	not compose_waived(name, "DC-10")
	image := service.image
	dc10_tag(image) == "latest"
	msg := sprintf("DC-10: image %q van service %q gebruikt de tag latest %s", [image, name, compose_plek(["services", name, "image"])])
}
