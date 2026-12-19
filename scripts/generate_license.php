#!/usr/bin/env php
<?php
declare(strict_types=1);

/**
 * Signal Forge Audio Labs — Offline Ed25519 .sfalic License Generator (PHP 8.3 + ext-sodium)
 *
 * Usage:
 *   1) Generate a new signing keypair (keep secret key offline/private!):
 *      php scripts/generate_license.php keygen
 *
 *   2) Sign a .sfalic license file for a customer:
 *      php scripts/generate_license.php sign <secret_key_hex> <owner_email> [product_id] [output_path]
 *
 * Example:
 *      php scripts/generate_license.php sign <128-hex-chars> user@example.com evoforge evoforge.sfalic
 */

if (!extension_loaded('sodium')) {
    fwrite(STDERR, "Error: PHP ext-sodium is required.\n");
    exit(1);
}

$cmd = $argv[1] ?? '';

if ($cmd === 'keygen') {
    $kp = sodium_crypto_sign_keypair();
    $secretHex = bin2hex(sodium_crypto_sign_secretkey($kp));
    $publicBin = sodium_crypto_sign_publickey($kp);
    $publicHex = bin2hex($publicBin);

    echo "=== Ed25519 Signing Keypair Generated ===\n";
    echo "SECRET KEY (KEEP PRIVATE, DO NOT COMMIT):\n{$secretHex}\n\n";
    echo "PUBLIC KEY (HEX):\n{$publicHex}\n\n";
    echo "C++ kPublicKey initializer (paste into src/licensing/SfalLicenseManager.h):\n";
    echo "static constexpr std::array<uint8_t, 32> kPublicKey = {\n";
    $bytes = array_values(unpack('C*', $publicBin));
    for ($i = 0; $i < 32; $i += 8) {
        $chunk = array_map(fn(int $b) => sprintf('0x%02X', $b), array_slice($bytes, $i, 8));
        echo '    ' . implode(', ', $chunk) . ($i < 24 ? ",\n" : "\n");
    }
    echo "};\n";
    exit(0);
}

if ($cmd === 'sign') {
    $secretHex = $argv[2] ?? '';
    $owner     = $argv[3] ?? '';
    $product   = $argv[4] ?? 'evoforge';
    $outPath   = $argv[5] ?? 'evoforge.sfalic';

    if ($secretHex === '' || $owner === '') {
        fwrite(STDERR, "Usage: php scripts/generate_license.php sign <secret_key_hex> <owner_email> [product_id] [output_path]\n");
        exit(1);
    }

    $secretBin = hex2bin($secretHex);
    if ($secretBin === false || strlen($secretBin) !== SODIUM_CRYPTO_SIGN_SECRETKEYBYTES) {
        fwrite(STDERR, "Error: Secret key must be " . (SODIUM_CRYPTO_SIGN_SECRETKEYBYTES * 2) . " hex characters.\n");
        exit(1);
    }

    $payloadJson = json_encode([
        'product' => $product,
        'owner'   => $owner,
        'type'    => 'perpetual',
        'issued'  => time(),
    ], JSON_UNESCAPED_SLASHES | JSON_THROW_ON_ERROR);

    $signature = sodium_crypto_sign_detached($payloadJson, $secretBin);
    $content   = base64_encode($payloadJson) . "\n" . base64_encode($signature) . "\n";

    if (file_put_contents($outPath, $content) === false) {
        fwrite(STDERR, "Error: Failed to write {$outPath}\n");
        exit(1);
    }

    echo "Signed license written to {$outPath}\n";
    echo "Payload: {$payloadJson}\n";
    exit(0);
}

echo "Usage:\n";
echo "  php scripts/generate_license.php keygen\n";
echo "  php scripts/generate_license.php sign <secret_key_hex> <owner_email> [product_id] [output_path]\n";
exit(1);
