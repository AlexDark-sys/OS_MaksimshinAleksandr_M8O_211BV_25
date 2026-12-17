CFLAGS = -std=c99 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -Wpedantic -O2
dag: main.c config.c dag.h
	$(CC) $(CFLAGS) main.c config.c -pthread -o dag
.PHONY: run test clean
run: dag
	./dag example.yaml
test: dag
	./dag example.yaml
	@tmp=$$(mktemp) || exit 1; trap 'rm -f "$$tmp"' EXIT; \
	sed '/^    mutex:/d; /id: job_5/,$$s/sleep 0.2/sleep 0.05; exit 1/' example.yaml > "$$tmp" || exit 1; \
	rc=0; ./dag "$$tmp" || rc=$$?; test "$$rc" = 1
clean:
	rm -f dag
