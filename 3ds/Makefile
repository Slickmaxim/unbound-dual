REPO := $(abspath ..)
.PHONY: 3ds
3ds:
	docker run --rm -v "$(REPO):/repo" -w /repo devkitpro/devkitarm:20260610@sha256:116afba8df8453961de2936ffab20dd441edf4d682856c1ec8b0e53d7ed0bbf5 bash /repo/gpsp3ds/build-companion.sh
