FROM alpine:latest

# Install dependencies
RUN apk add --no-cache \
    build-base \
    cmake \
    curl-dev \
    openssl-dev \
    libwebsockets-dev \
    libmicrohttpd-dev \
    sqlite-dev \
    pkgconfig

# Set working directory
WORKDIR /app

# Copy source code
COPY . .

# Build the application
RUN rm -rf build && mkdir build && cd build && \
    cmake .. && \
    make

# Create logs directory
RUN mkdir logs

# Run the application
CMD ["./build/arbitrage_bot"]
