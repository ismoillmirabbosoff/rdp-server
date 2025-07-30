FROM ubuntu:22.04

# Zarur paketlar
RUN apt-get update && apt-get install -y \
    build-essential cmake pkg-config \
    libx11-dev libxext-dev libxfixes-dev \
    libxrandr-dev libxtst-dev libssl-dev \
    openssl

# Ishchi katalog
WORKDIR /app

# Hammasini konteynerga nusxalash
COPY . .

# Build scriptni ishga tushirish
RUN chmod +x build.sh && ./build.sh

# Port (agar kerak bo‘lsa)
EXPOSE 3389

# Run
CMD ["./build/rdp-server"]
