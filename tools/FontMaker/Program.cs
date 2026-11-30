using System;
using System.Collections.Generic;
using System.Drawing;
using System.Drawing.Drawing2D;
using System.Drawing.Text;
using System.IO;

// The lettering of Polaris's window, drawn here: PolarisPanel.ttf, a grotesque of one stroke width, after the
// lettering printed on the instrument's grey plates. Taken from Expanse's FontMaker (there from Lyserginum's), with a
// heavier pen.
// Glyphs.cs holds the letters' axes, Pen.cs the pen that turns an axis into an outline, TrueType.cs writes the file.
// Build:  csc /out:tools\FontMaker\bin\FontMaker.exe tools\FontMaker\*.cs
// Usage:  FontMaker.exe <output folder>   -> PolarisPanel.ttf and preview.png there
namespace PolarisFonts
{
    static class Program
    {
        static int Main (string[] args)
        {
            var folder = args.Length > 0 ? args[0] : Directory.GetCurrentDirectory();
            Directory.CreateDirectory (folder);

            var font = new TrueType { Family = "Polaris Panel", Style = "Regular", Ascent = 900, Descent = 220, CapHeight = 700 };
            font.Glyphs.Add (NotDef (520, 700));
            foreach (var g in Glyphs.All())
            {
                var outline = new TrueType.Outline { Advance = g.Advance };
                foreach (var stroke in g.Strokes)
                    Pen.Draw (stroke, outline.Contours);
                font.CharToGlyph[g.Char] = font.Glyphs.Count;
                font.Glyphs.Add (outline);
            }
            var file = Path.Combine (folder, "PolarisPanel.ttf");
            File.WriteAllBytes (file, font.Build());
            Console.WriteLine ("written " + file + " (" + font.Glyphs.Count + " glyphs)");

            Preview (file, Path.Combine (folder, "preview.png"));
            return 0;
        }

        // .notdef: an empty box
        static TrueType.Outline NotDef (int advance, int height)
        {
            var o = new TrueType.Outline { Advance = advance };
            int x0 = 60, x1 = advance - 60, y0 = 0, y1 = height, t = 60;
            o.Contours.Add (new List<int[]> { new[] { x0, y0 }, new[] { x0, y1 }, new[] { x1, y1 }, new[] { x1, y0 } });
            o.Contours.Add (new List<int[]> { new[] { x0 + t, y0 + t }, new[] { x1 - t, y0 + t }, new[] { x1 - t, y1 - t }, new[] { x0 + t, y1 - t } });
            return o;
        }

        // The lettering in the sizes the panel uses, pale on the dark plate
        static void Preview (string fontFile, string image)
        {
            var fonts = new PrivateFontCollection();
            fonts.AddFontFile (fontFile);
            using (var bmp = new Bitmap (1400, 640))
            using (var g = Graphics.FromImage (bmp))
            {
                g.SmoothingMode = SmoothingMode.AntiAlias;
                g.TextRenderingHint = TextRenderingHint.AntiAlias;
                // dark print on the light grey panel, as the instrument has it
                g.Clear (Color.FromArgb (0xd6, 0xd5, 0xd0));
                using (var big = new Font (fonts.Families[0], 60f, FontStyle.Regular, GraphicsUnit.Pixel))
                using (var mid = new Font (fonts.Families[0], 24f, FontStyle.Regular, GraphicsUnit.Pixel))
                using (var small = new Font (fonts.Families[0], 12f, FontStyle.Regular, GraphicsUnit.Pixel))
                using (var name = new SolidBrush (Color.FromArgb (0xb4, 0x5a, 0x10)))
                using (var ink = new SolidBrush (Color.FromArgb (0x15, 0x15, 0x15)))
                {
                    g.DrawString ("POLARIS", big, name, 24, 16);
                    g.DrawString ("ABCDEFGHIJKLMNOPQRSTUVWXYZ", big, ink, 24, 96);
                    g.DrawString ("abcdefghijklmnopqrstuvwxyz", big, ink, 24, 176);
                    g.DrawString ("0123456789 .,:;'\"!?-+/\\%()[]", big, ink, 24, 256);
                    g.DrawString ("<>=_*#$&@^|~`", big, ink, 24, 336);
                    g.DrawString ("OSCILLATORS  FILTER  MODULATION  PROGRAMMER  LOUDNESS ENVELOPE  OSC 2 DETUNE", mid, ink, 24, 430);
                    g.DrawString ("Natural minor  Harmonic minor  4 bars  1/16  Phrygian dominant  C# D# F# G# A#", mid, ink, 24, 474);
                    g.DrawString ("ATTACK  DECAY  SUSTAIN  RELEASE  LFO  SINE  SQUARE  S/H  X-MOD  SYNC  SAW  PULSE  HALF  FULL  KBD  GROUP  WRITE  POLYPHONIC SYNTHESIZER",
                                  small, ink, 24, 530);
                    g.DrawString ("SYNTH  ARP  PRESETS  SAVE AS  INIT  GENERATE  The quick brown fox jumps over the lazy dog",
                                  small, ink, 24, 560);
                }
                bmp.Save (image, System.Drawing.Imaging.ImageFormat.Png);
            }
        }
    }
}
