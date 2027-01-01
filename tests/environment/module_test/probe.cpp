// Own harmless module, no dependency on Paint or third-party plugins.
extern "C" __attribute__((visibility("default"))) int paint_env_probe(int x) {
    return x * 3 + 7;
}
