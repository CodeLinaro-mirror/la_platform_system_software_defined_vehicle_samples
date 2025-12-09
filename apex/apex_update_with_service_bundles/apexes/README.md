<!-- Copyright 2024 Google LLC -->

# APEXes

The directory contains two APEXes

-   `com.sdv.google.sample.apex.provider` packs the `Provider` Service Bundle
    which

    -   v1: Publishes `TirePressure` via Data Tunnel and serves `TireStatus` via
        RPC
    -   v2: Publishes `TirePressureV2` via Data Tunnel and serves `TireStatusV2`
        via RPC

-   `com.sdv.google.sample.apex.consumer` packs the `Consumer` Service Bundle
    which

    -   v1: Subscribes to `TirePressure` via Data Tunnel and consumes
        `TireStatus` with `GetTireStatusRequest` via RPC
    -   v2: Subscribes to `TirePressureV2` via Data Tunnel and consumes
        `TireStatusV2` with `GetTireStatusRequestV2` via RPC
