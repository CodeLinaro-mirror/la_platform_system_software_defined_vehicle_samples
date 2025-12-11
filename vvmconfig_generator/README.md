<!-- Copyright 2024 Google LLC -->

An example JSON file to use as input for the `vvmconfig_generator` tool.

It produces a `vvmconfig.example` target.

`vvmconfig.example` is used by the sample SDV VMs `sdv_core_cf` and
`sdv_ivi_cf`.

## 'policies' field

The 'policies' field contains an array of two DICE policies

-   A DICE policy against the Android SDV DICE chain at `PolicyIndex` `0`.

-   A DICE policy aganst the Secure World DICE chain at `PolicyIndex` `1`.

These policies are used for all VM instances within this example SDV mesh.

### Android SDV DICE policy

It contains 5 constraint lists which correspond to the ExplicitKeyDiceCertChain
version, the UDS, and the 3 CDI layers in the reference Android SDV DICE chain.

#### 1st constraint list: ExplicitKeyDiceCertChain version

-   Matches against the ExplicitKeyDiceCertChain version. Curently, the only
    version is 1.

-   Not verified in this DICE policy.

#### 2nd constraint list: UDS Public key

-   Expects to match UDS public key

-   Not being verified in DICE policy check, because the UDS public key is
    unique to a particular vehicle, while the policies in the vvmconfig are
    common to all vehicles of the same model or platform.

#### 3rd constraint list: CDI0 layer

-   Expects to match CDI0 layer

-   Checks exact match of code hash, which is alternative to security version
    check

-   Checks exact match of component name

#### 4th constraint list: CDI1 layer

-   Expects to match CDI1 layer

-   Checks that security version is >= 2

-   Checks exact match of component name. For example, this could be based on
    the assumption that the software for the CDI1 layer with security version 1
    has a known vulnerability and not trusted any more.

#### 5th constraint list: Android HLOS CDI layer

-   Expects to match Android SDV (leaf) CDI layer

-   Checks that component version (system OS version) is >= 15

-   Checks exact match of component name

-   Checks that security version (system security patch level) is >= 20241105

-   Checks that system_ext security patch level is >= 20241105

-   Checks that product security patch level is >= 20241105

-   Checks that vendor security patch level is >= 20241105

-   Checks that boot security patch level is >= 20241105

### Secure world DICE policy

It contains 3 constraint lists which correspond to the ExplicitKeyDiceCertChain
version, the UDS, and a single CDI layer in the reference Secure World DICE
chain.

#### 1st constraint list: ExplicitKeyDiceCertChain version

-   Matches against the ExplicitKeyDiceCertChain version. Curently, the only
    version is 1.

-   Not verified in this DICE policy.

#### 2nd constraint list: UDS Public key

-   Expects to match UDS public key

-   Not being verified in DICE policy check, because the UDS public key is
    unique to a particular vehicle, while the policies in the vvmconfig are
    common to all vehicles of the same model or platform.

#### 3rd constraint list: CDI0 layer

-   Expects to match Keymint (leaf) CDI layer

-   Checks exact match of issuer

-   Checks exact match of subject
