param(
    [Parameter(Mandatory = $true)][string]$InputIco,
    [Parameter(Mandatory = $true)][string]$OutputIco,
    [string]$PreviewPng = ""
)

Add-Type -TypeDefinition @"
using System;
using System.Collections.Generic;
using System.IO;
using System.IO.Compression;

public static class CompactPngEncoder {
    private static readonly uint[] CrcTable = BuildCrcTable();

    private static uint[] BuildCrcTable() {
        var t = new uint[256];
        for (uint n = 0; n < 256; n++) {
            uint c = n;
            for (int k = 0; k < 8; k++) c = (c & 1) != 0 ? (0xEDB88320u ^ (c >> 1)) : (c >> 1);
            t[n] = c;
        }
        return t;
    }

    private static uint Crc32(byte[] type4, byte[] data) {
        uint c = 0xFFFFFFFFu;
        for (int i = 0; i < 4; i++) c = CrcTable[(c ^ type4[i]) & 0xFF] ^ (c >> 8);
        if (data != null) for (int i = 0; i < data.Length; i++) c = CrcTable[(c ^ data[i]) & 0xFF] ^ (c >> 8);
        return c ^ 0xFFFFFFFFu;
    }

    private static void WriteBE32(Stream s, uint v) {
        s.WriteByte((byte)(v >> 24));
        s.WriteByte((byte)(v >> 16));
        s.WriteByte((byte)(v >> 8));
        s.WriteByte((byte)v);
    }

    private static void WriteChunk(Stream s, string tag, byte[] data) {
        byte[] tagBytes = System.Text.Encoding.ASCII.GetBytes(tag);
        uint len = data == null ? 0u : (uint)data.Length;
        WriteBE32(s, len);
        s.Write(tagBytes, 0, 4);
        if (len > 0) s.Write(data, 0, data.Length);
        WriteBE32(s, Crc32(tagBytes, data));
    }

    public static byte[] EncodeIndexedPngFromBottomUpDib(byte[] allBytes, int offset) {
        int w = BitConverter.ToInt32(allBytes, offset + 4);
        int h = BitConverter.ToInt32(allBytes, offset + 8) / 2;
        int hdrLen = BitConverter.ToInt32(allBytes, offset);
        int xorStart = offset + hdrLen;
        int stride = w * 4;

        var exactCounts = new Dictionary<uint, int>();
        var topDown = new uint[w * h];
        for (int y = 0; y < h; y++) {
            int srcRow = xorStart + (h - 1 - y) * stride;
            for (int x = 0; x < w; x++) {
                int p = srcRow + x * 4;
                uint b = allBytes[p + 0];
                uint g = allBytes[p + 1];
                uint r = allBytes[p + 2];
                uint a = allBytes[p + 3];
                if (a == 0) { r = 0; g = 0; b = 0; }
                uint rgba = (r << 24) | (g << 16) | (b << 8) | a;
                topDown[y * w + x] = rgba;
                int c;
                exactCounts[rgba] = exactCounts.TryGetValue(rgba, out c) ? (c + 1) : 1;
            }
        }

        var sorted = new List<KeyValuePair<uint, int>>(exactCounts);
        sorted.Sort((x, y) => y.Value.CompareTo(x.Value));
        int palCount = Math.Min(64, sorted.Count);
        var palette = new uint[palCount];
        var colorToIdx = new Dictionary<uint, byte>(palCount);
        for (int i = 0; i < palCount; i++) {
            palette[i] = sorted[i].Key;
            colorToIdx[palette[i]] = (byte)i;
        }

        var idxGrid = new byte[w * h];
        for (int i = 0; i < topDown.Length; i++) {
            byte idx;
            uint c = topDown[i];
            if (!colorToIdx.TryGetValue(c, out idx)) {
                int r = (int)((c >> 24) & 0xFF);
                int g = (int)((c >> 16) & 0xFF);
                int b = (int)((c >> 8) & 0xFF);
                int a = (int)(c & 0xFF);
                int bestDist = int.MaxValue;
                byte bestIdx = 0;
                for (int p = 0; p < palCount; p++) {
                    uint pc = palette[p];
                    int dr = r - (int)((pc >> 24) & 0xFF);
                    int dg = g - (int)((pc >> 16) & 0xFF);
                    int db = b - (int)((pc >> 8) & 0xFF);
                    int da = a - (int)(pc & 0xFF);
                    int d = dr * dr + dg * dg + db * db + da * da;
                    if (d < bestDist) { bestDist = d; bestIdx = (byte)p; }
                }
                idx = bestIdx;
                colorToIdx[c] = idx;
            }
            idxGrid[i] = idx;
        }

        var raw = new byte[h * (1 + w)];
        uint s1 = 1u, s2 = 0u;
        int outPos = 0;
        for (int y = 0; y < h; y++) {
            int rowOff = y * w;
            raw[outPos++] = 0; // None filter pairs cleanly with flat indexed runs
            s1 = (s1 + 0u) % 65521u;
            s2 = (s2 + s1) % 65521u;
            for (int x = 0; x < w; x++) {
                byte val = idxGrid[rowOff + x];
                raw[outPos++] = val;
                s1 = (s1 + val) % 65521u;
                s2 = (s2 + s1) % 65521u;
            }
        }
        uint adler = (s2 << 16) | s1;

        var zms = new MemoryStream();
        zms.WriteByte(0x78);
        zms.WriteByte(0xDA);
        CompressionLevel lvl = CompressionLevel.Optimal;
        CompressionLevel smallest;
        if (Enum.TryParse("SmallestSize", out smallest)) lvl = smallest;
        using (var ds = new DeflateStream(zms, lvl, true)) {
            ds.Write(raw, 0, raw.Length);
        }
        WriteBE32(zms, adler);
        byte[] idat = zms.ToArray();

        var ihdr = new MemoryStream();
        WriteBE32(ihdr, (uint)w);
        WriteBE32(ihdr, (uint)h);
        ihdr.WriteByte(8);
        ihdr.WriteByte(3); // Indexed color (PLTE + tRNS)
        ihdr.WriteByte(0);
        ihdr.WriteByte(0);
        ihdr.WriteByte(0);

        byte[] plte = new byte[palCount * 3];
        int lastAlpha = -1;
        for (int i = 0; i < palCount; i++) {
            uint c = palette[i];
            plte[i * 3 + 0] = (byte)((c >> 24) & 0xFF);
            plte[i * 3 + 1] = (byte)((c >> 16) & 0xFF);
            plte[i * 3 + 2] = (byte)((c >> 8) & 0xFF);
            if ((c & 0xFF) < 255) lastAlpha = i;
        }
        byte[] trns = null;
        if (lastAlpha >= 0) {
            trns = new byte[lastAlpha + 1];
            for (int i = 0; i <= lastAlpha; i++) trns[i] = (byte)(palette[i] & 0xFF);
        }

        var png = new MemoryStream();
        png.Write(new byte[] { 137, 80, 78, 71, 13, 10, 26, 10 }, 0, 8);
        WriteChunk(png, "IHDR", ihdr.ToArray());
        WriteChunk(png, "PLTE", plte);
        if (trns != null) WriteChunk(png, "tRNS", trns);
        WriteChunk(png, "IDAT", idat);
        WriteChunk(png, "IEND", null);
        return png.ToArray();
    }
}
"@

$bytes = [System.IO.File]::ReadAllBytes($InputIco)
$count = [BitConverter]::ToUInt16($bytes, 4)

$entries = @()
for ($i = 0; $i -lt $count; $i++) {
    $off = 6 + $i * 16
    $w = $bytes[$off]
    if ($w -eq 0) { $w = 256 }
    $len = [BitConverter]::ToInt32($bytes, $off + 8)
    $imgOff = [BitConverter]::ToInt32($bytes, $off + 12)

    if ($w -eq 16 -or $w -eq 32) {
        $chunk = New-Object byte[] $len
        [Array]::Copy($bytes, $imgOff, $chunk, 0, $len)
        $entries += [PSCustomObject]@{ Dim = $w; Data = $chunk }
    } elseif ($w -eq 256) {
        $png = [CompactPngEncoder]::EncodeIndexedPngFromBottomUpDib($bytes, $imgOff)
        if ($PreviewPng -ne "") {
            [System.IO.File]::WriteAllBytes($PreviewPng, $png)
        }
        $entries += [PSCustomObject]@{ Dim = $w; Data = $png }
    }
}

$out = New-Object System.IO.MemoryStream
$bw = New-Object System.IO.BinaryWriter($out)
$bw.Write([uint16]0)
$bw.Write([uint16]1)
$bw.Write([uint16]$entries.Count)

$dataOffset = 6 + 16 * $entries.Count
foreach ($e in $entries) {
    $dimByte = if ($e.Dim -ge 256) { [byte]0 } else { [byte]$e.Dim }
    $bw.Write($dimByte)
    $bw.Write($dimByte)
    $bw.Write([byte]0)
    $bw.Write([byte]0)
    $bw.Write([uint16]1)
    $bw.Write([uint16]32)
    $bw.Write([uint32]$e.Data.Length)
    $bw.Write([uint32]$dataOffset)
    $dataOffset += $e.Data.Length
}
$bw.Flush()
foreach ($e in $entries) {
    $out.Write($e.Data, 0, $e.Data.Length)
}
$compactBytes = $out.ToArray()
$bw.Dispose()

[System.IO.File]::WriteAllBytes($OutputIco, $compactBytes)
"Compressed $OutputIco to $($compactBytes.Length) bytes ($($entries.Count) frames)"
