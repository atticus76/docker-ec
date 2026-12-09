FROM gcc:14 AS build
WORKDIR /app
COPY repl.cpp lib.cpp lib.h regex.h ./
RUN g++ -std=c++17 -Wall -O2 -static repl.cpp lib.cpp -o repl

FROM debian:bookworm-slim
COPY --from=build /app/repl /usr/local/bin/repl
ENTRYPOINT ["repl"]
