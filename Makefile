.PHONY: run build clean

# Build and launch CacheScope.
run:
	./scripts/dev.sh

# Compile without launching the server.
build:
	cmake -S . -B build
	cmake --build build --target cachescope_backend --parallel 2

# Remove generated build files.
clean:
	rm -rf build
