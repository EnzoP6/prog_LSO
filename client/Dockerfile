FROM gcc:13

WORKDIR /app

COPY . .

RUN gcc client.c -o client

CMD ["./client"]