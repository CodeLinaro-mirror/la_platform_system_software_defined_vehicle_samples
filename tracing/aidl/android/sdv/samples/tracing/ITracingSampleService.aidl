// Copyright 2023 Google LLC

package android.sdv.samples.tracing;

interface ITracingSampleService {
    void doBusyWork(int duration_ms);
    void eatMemory(int size);
}
