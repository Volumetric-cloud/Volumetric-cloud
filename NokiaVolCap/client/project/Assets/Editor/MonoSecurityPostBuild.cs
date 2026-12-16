using System;
using System.IO;
using System.Xml;
using UnityEditor;
using UnityEditor.Build;
using UnityEditor.Build.Reporting;
using UnityEngine;

public sealed class MonoSecurityPostBuild
    : IPostprocessBuildWithReport
{
    public int callbackOrder => 1000;

    public void OnPostprocessBuild(BuildReport report)
    {
        if (report.summary.platform != BuildTarget.StandaloneWindows &&
            report.summary.platform != BuildTarget.StandaloneWindows64)
        {
            return;
        }

        string buildDirectory = Path.GetDirectoryName(
            Path.GetFullPath(report.summary.outputPath));

        string monoDirectory = Path.Combine(
            buildDirectory, "MonoBleedingEdge", "etc", "mono");

        if (!Directory.Exists(monoDirectory))
        {
            Debug.Log("[MonoSecurity] No Mono configuration directory found.");
            return;
        }

        foreach (string version in new[] { "2.0", "4.0", "4.5" })
        {
            string path = Path.Combine(
                monoDirectory, version, "web.config");

            if (!File.Exists(path))
            {
                throw new BuildFailedException(
                    $"[MonoSecurity] Missing configuration: {path}");
            }

            try
            {
                SecureConfiguration(path);
            }
            catch (Exception exception)
            {
                throw new BuildFailedException(
                    $"[MonoSecurity] Failed to secure {path}: {exception.Message}");
            }
        }
    }

    private static void SecureConfiguration(string path)
    {
        var document = new XmlDocument
        {
            PreserveWhitespace = true,
            XmlResolver = null
        };

        document.Load(path);

        XmlNodeList forms = document.SelectNodes(
            "//authentication/forms");

        if (forms == null || forms.Count != 1)
        {
            throw new InvalidDataException(
                "Expected exactly one forms authentication element.");
        }

        var element = (XmlElement)forms[0];

        if (element.GetAttribute("requireSSL") == "true")
        {
            Debug.Log($"[MonoSecurity] Already secured: {path}");
            return;
        }

        element.SetAttribute("requireSSL", "true");
        document.Save(path);

        Debug.Log($"[MonoSecurity] Secured: {path}");
    }
}