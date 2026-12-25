param($name)
Add-Type -AssemblyName System.Windows.Forms,System.Drawing
$b=[Windows.Forms.Screen]::PrimaryScreen.Bounds; $i=New-Object Drawing.Bitmap $b.Width,$b.Height
[Drawing.Graphics]::FromImage($i).CopyFromScreen(0,0,0,0,$i.Size); New-Item -ItemType Directory -Force shots|Out-Null; $i.Save("$pwd\shots\$name.png")
