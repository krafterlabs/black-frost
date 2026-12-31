.DEFAULT_GOAL := help
ARGS = $(if $(CONFIG),--config $(CONFIG)) $(if $(PLATFORM),--platform $(PLATFORM))

.PHONY: help setup all build test check format clean install run edit

help:
	@./bfrost --help

setup:
	@./bfrost setup $(if $(FOR),--for $(FOR)) $(ARGS)

run:
	@./bfrost run $(GAME) $(ARGS)

edit:
	@./bfrost edit $(GAME)

all build test clean format check install:
	@./bfrost $@ $(ARGS)
