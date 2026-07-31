#!/usr/bin/env bash
# Completar al llegar al lab con las IPs reales
IP_KM=192.168.x.x
IP_KS=192.168.x.x
IP_MS=192.168.x.x

IP_KM=$IP_KM IP_KS=$IP_KS IP_MS=$IP_MS ./scripts/preparar_prueba.sh "$1"
