using System.Text;

namespace CodexUefnTools.Cli;

internal static class PythonScriptTemplates
{
    private const string TemplateDirectory = "Python";

    public static string Render(string scriptName)
    {
        if (Path.IsPathRooted(scriptName) || scriptName.Contains("..", StringComparison.Ordinal))
        {
            throw new ArgumentException($"Invalid Python script template name: {scriptName}", nameof(scriptName));
        }

        var path = Path.Combine(AppContext.BaseDirectory, TemplateDirectory, scriptName);
        if (!File.Exists(path))
        {
            throw new FileNotFoundException($"Python script template was not found: {path}", path);
        }

        return File.ReadAllText(path, Encoding.UTF8);
    }
}
