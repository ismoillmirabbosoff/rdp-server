FROM ubuntu:22.04

ENV DEBIAN_FRONTEND=noninteractive

RUN apt-get update && apt-get install -y \
    build-essential net-tools cmake pkg-config \
    libx11-dev libxext-dev libxfixes-dev \
    libxrandr-dev libxtst-dev libssl-dev \
    openssl \
    xfce4 xfce4-goodies xorg dbus-x11 x11-xserver-utils \
    xrdp sudo

RUN adduser --disabled-password --gecos "" rdpuser && \
    echo 'rdpuser:rdppassword' | chpasswd && \
    adduser rdpuser sudo

RUN echo "xfce4-session" > /home/rdpuser/.xsession && \
    mkdir -p /home/rdpuser/.config && \
    chown -R rdpuser:rdpuser /home/rdpuser

EXPOSE 3389

WORKDIR /app
COPY . .

RUN chmod +x build.sh start.sh && ./build.sh

CMD ["./start.sh"]


