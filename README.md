# Nano Ground Station Client

## Prerequisites

The project requires GCC, GNU Make, and Docker Engine. On Debian, install GCC and Make from the configured APT repositories:

```sh
sudo apt-get update
sudo apt-get install -y gcc make
gcc --version
make --version
```

APT installs the versions available for your Debian release. The development environment used for this project has GCC 15.2.0 and GNU Make 4.4.1; those exact versions may not be available in every Debian release's default repositories. Check candidates with `apt-cache policy gcc make` before installing if exact versions are required.

## Install Docker

Install Docker Engine from Docker's official Debian repository:

```sh
sudo apt-get update
sudo apt-get install -y ca-certificates curl
sudo install -m 0755 -d /etc/apt/keyrings
sudo curl -fsSL https://download.docker.com/linux/debian/gpg -o /etc/apt/keyrings/docker.asc
sudo chmod a+r /etc/apt/keyrings/docker.asc
```

Add the Docker APT repository:

```sh
. /etc/os-release
architecture=$(dpkg --print-architecture)
sudo tee /etc/apt/sources.list.d/docker.sources > /dev/null <<EOF
Types: deb
URIs: https://download.docker.com/linux/debian
Suites: ${VERSION_CODENAME}
Components: stable
Architectures: ${architecture}
Signed-By: /etc/apt/keyrings/docker.asc
EOF
```

Install and start Docker:

```sh
sudo apt-get update
sudo apt-get install -y docker-ce docker-ce-cli containerd.io docker-buildx-plugin docker-compose-plugin docker-ce-rootless-extras
sudo systemctl enable --now docker
sudo docker run hello-world
```

## Docker Access

To run Docker commands without `sudo`, add your account to the `docker` group. Create the group only if it does not already exist:

```sh
getent group docker || sudo groupadd docker
sudo usermod -aG docker "$USER"
newgrp docker
docker run hello-world
```

Membership in the `docker` group grants root-equivalent control of the host Docker daemon. This is convenient, but it is not Rootless Docker.

## Mock Server

Integration tests are enabled by default in `client/test/config/app_config.h`. Start the mock server before running them. From the repository root, load the provided image and start it:

```sh
docker load -i station-and-sat-mock-1.0.1.tar.gz
docker run --rm --name station-and-sat-mock \
  -p 5001:5001 \
  -p 5002:5002 \
  -p 5003:5003 \
  station-and-sat-mock
```

Keep this running while you run the integration tests in another terminal. To disable them, set `ENABLE_INTEGRATION_TESTS` to `false` in `client/test/config/app_config.h`.

## Run Tests

From the `client` directory:

```sh
make test
./build/test/nano-ground-client
```

The test executable name follows the current `TEST_TARGET` in the Makefile.

## Run the App

From the `client` directory:

```sh
make
./build/src/nano-ground-client
```

The client connects to the configured command, ACK, and response ports. Type a supported command such as `PING`, `TEMP`, `BATTERY`, `UPTIME`, or `RSTCNT` in the terminal.

