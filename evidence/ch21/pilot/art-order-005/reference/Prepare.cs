using System;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Imaging;
using System.Runtime.InteropServices;

// Prepares generated paintings without distorting their proportions.
public static class ArtPreparation
{
    // Finds the common unit for an exact integer aspect-ratio crop.
    private static int commonDivisor(int first, int second)
    {
        while (second != 0)
        {
            int remainder = first % second;
            first = second;
            second = remainder;
        }
        return first;
    }

    // Reads or writes BGRA pixels in a bitmap using a managed buffer.
    private static byte[] pixels(Bitmap image, byte[] replacement = null)
    {
        var area = new Rectangle(0, 0, image.Width, image.Height);
        var data = image.LockBits(area, ImageLockMode.ReadWrite,
            PixelFormat.Format32bppArgb);
        var bytes = new byte[data.Stride * image.Height];
        if (replacement == null)
        {
            Marshal.Copy(data.Scan0, bytes, 0, bytes.Length);
        }
        else
        {
            Marshal.Copy(replacement, 0, data.Scan0, bytes.Length);
        }
        image.UnlockBits(data);
        return bytes;
    }

    // Makes a detached ARGB bitmap from a source PNG.
    private static Bitmap read(string path)
    {
        using (var source = new Bitmap(path))
        {
            var result = new Bitmap(source.Width, source.Height,
                PixelFormat.Format32bppArgb);
            using (var canvas = Graphics.FromImage(result))
            {
                canvas.CompositingMode = CompositingMode.SourceCopy;
                canvas.DrawImageUnscaled(source, 0, 0);
            }
            return result;
        }
    }

    // Cleans faint alpha residue and restores opaque painted interiors.
    private static Rectangle cleanAlpha(Bitmap image)
    {
        var bytes = pixels(image);
        int left = image.Width, top = image.Height, right = 0, bottom = 0;
        for (int y = 0; y < image.Height; ++y)
        {
            for (int x = 0; x < image.Width; ++x)
            {
                int offset = (y * image.Width + x) * 4;
                int alpha = bytes[offset + 3];
                alpha = alpha <= 8 ? 0 : alpha >= 240 ? 255 :
                    (alpha - 8) * 255 / 232;
                bytes[offset + 3] = (byte)alpha;
                if (alpha == 0)
                {
                    bytes[offset] = 0;
                    bytes[offset + 1] = 0;
                    bytes[offset + 2] = 0;
                }
                if (alpha > 0)
                {
                    left = Math.Min(left, x);
                    top = Math.Min(top, y);
                    right = Math.Max(right, x);
                }
                if (alpha == 255)
                {
                    bottom = Math.Max(bottom, y);
                }
            }
        }
        pixels(image, bytes);
        return Rectangle.FromLTRB(left, top, right + 1, bottom + 1);
    }

    // Resizes proportionally and either crops scenery or pads a figure.
    public static string prepare(string input, string output,
        int width, int height, bool transparent)
    {
        using (var source = read(input))
        using (var result = new Bitmap(width, height,
            PixelFormat.Format32bppArgb))
        {
            Rectangle crop = new Rectangle(0, 0,
                source.Width, source.Height);
            RectangleF destination;
            if (transparent)
            {
                crop = cleanAlpha(source);
                double scale = Math.Min((width - 32.0) / crop.Width,
                    (height - 16.0) / crop.Height);
                float w = (float)(crop.Width * scale);
                float h = (float)(crop.Height * scale);
                destination = new RectangleF((width - w) / 2,
                    height - h, w, h);
            }
            else
            {
                int divisor = commonDivisor(width, height);
                int unitWidth = width / divisor;
                int unitHeight = height / divisor;
                int units = Math.Min(source.Width / unitWidth,
                    source.Height / unitHeight);
                int w = units * unitWidth;
                int h = units * unitHeight;
                crop = new Rectangle((source.Width - w) / 2,
                    (source.Height - h) / 2, w, h);
                destination = new RectangleF(0, 0, width, height);
            }
            using (var canvas = Graphics.FromImage(result))
            using (var attributes = new ImageAttributes())
            {
                canvas.Clear(transparent ? Color.Transparent : Color.Black);
                canvas.CompositingMode = CompositingMode.SourceCopy;
                canvas.InterpolationMode =
                    InterpolationMode.HighQualityBicubic;
                canvas.PixelOffsetMode = PixelOffsetMode.HighQuality;
                attributes.SetWrapMode(WrapMode.TileFlipXY);
                var corners = new PointF[]
                {
                    new PointF(destination.Left, destination.Top),
                    new PointF(destination.Right, destination.Top),
                    new PointF(destination.Left, destination.Bottom)
                };
                canvas.DrawImage(source, corners, crop,
                    GraphicsUnit.Pixel, attributes);
            }
            var bytes = pixels(result);
            for (int offset = 3; offset < bytes.Length; offset += 4)
            {
                if (!transparent || bytes[offset] >= 250)
                {
                    bytes[offset] = 255;
                }
                else if (bytes[offset] <= 3)
                {
                    bytes[offset] = 0;
                }
            }
            pixels(result, bytes);
            result.Save(output, ImageFormat.Png);
            return String.Format(
                "Source {0}x{1}; crop x={2}, y={3}, w={4}, h={5}; " +
                "destination x={6:F3}, y={7:F3}, w={8:F3}, h={9:F3}.",
                source.Width, source.Height, crop.X, crop.Y,
                crop.Width, crop.Height, destination.X, destination.Y,
                destination.Width, destination.Height);
        }
    }

    // Checks every pixel and reports alpha coverage and contact points.
    public static string inspect(string path, bool transparent)
    {
        using (var image = read(path))
        {
            var bytes = pixels(image);
            int clear = 0, opaque = 0, partial = 0, bottom = 0;
            for (int offset = 3; offset < bytes.Length; offset += 4)
            {
                int alpha = bytes[offset];
                if (alpha == 0) ++clear;
                else if (alpha == 255) ++opaque;
                else ++partial;
                if (offset >= (image.Height - 1) * image.Width * 4 &&
                    alpha == 255) ++bottom;
            }
            bool corners = image.GetPixel(0, 0).A == 0 &&
                image.GetPixel(image.Width - 1, 0).A == 0 &&
                image.GetPixel(0, image.Height - 1).A == 0 &&
                image.GetPixel(image.Width - 1, image.Height - 1).A == 0;
            bool pass = transparent ? corners && opaque > 0 && bottom > 0 :
                clear == 0 && partial == 0;
            if (!pass) throw new Exception("Alpha check failed: " + path);
            return String.Format(
                "{0}x{1}; clear={2}; opaque={3}; edge-alpha={4}; " +
                "opaque bottom pixels={5}; transparent corners={6}",
                image.Width, image.Height, clear, opaque, partial,
                bottom, corners);
        }
    }
}
