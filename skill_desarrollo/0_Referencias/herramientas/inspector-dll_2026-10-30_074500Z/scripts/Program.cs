using System.Reflection.Metadata;
using System.Reflection.PortableExecutable;
// Lista los tipos de una DLL y si se compiló con optimización (Release) o sin ella (Debug).
using var fs = File.OpenRead(args[0]);
using var pe = new PEReader(fs);
var md = pe.GetMetadataReader();
var types = md.TypeDefinitions.Select(h => md.GetTypeDefinition(h))
  .Select(t => md.GetString(t.Namespace) + "." + md.GetString(t.Name)).Where(n => !n.Contains('<')).OrderBy(n => n).ToArray();
string modo = "?";
foreach (var h in md.GetAssemblyDefinition().GetCustomAttributes()) {
  var a = md.GetCustomAttribute(h);
  if (a.Constructor.Kind != HandleKind.MemberReference) continue;
  var mr = md.GetMemberReference((MemberReferenceHandle)a.Constructor);
  if (mr.Parent.Kind != HandleKind.TypeReference || md.GetString(md.GetTypeReference((TypeReferenceHandle)mr.Parent).Name) != "DebuggableAttribute") continue;
  var b = md.GetBlobBytes(a.Value); int flags = BitConverter.ToInt32(b, 2);
  modo = (flags & 0x100) != 0 ? "Debug (sin optimizar)" : "Release";
}
File.WriteAllText(args[1], $"tipos={types.Length} modo={modo}\n" + string.Join("\n", types));
