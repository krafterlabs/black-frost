.DEFAULT_GOAL := help
ARGS = $(if $(CONFIG),--config $(CONFIG)) $(if $(PLATFORM),--platform $(PLATFORM))
OPEN = $(if $(filter game,$(MAKECMDGOALS)),run,edit)

.PHONY: help setup build test check format clean run game

help:
	@./bfrost --help

setup:
	@./bfrost setup $(if $(FOR),--for $(FOR)) $(ARGS)

run:
	@./bfrost $(OPEN) $(GAME) $(ARGS)

game:
	@:

build test clean format check:
	@./bfrost $@ $(ARGS)
