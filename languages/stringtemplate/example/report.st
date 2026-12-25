<!
   report.st - the HTML page of a nightly build report.

   Attributes:
     project    name, version, url
     build      number, branch, commit, started, duration, ok
     modules    list of {name, tests, failures, skipped, coverage, messages}
     failures   list of {test, file, line, message, trace}
     authors    names of the people whose commits are in this build
     options    showPassed, theme
     history    list of {number, ok, started, duration}
!>
\<!DOCTYPE html>
\<html lang="en">
\<head>
  \<meta charset="utf-8">
  \<title><project.name; format="xml-encode"> build #<build.number>\</title>
  \<style>
    body { font-family: sans-serif; margin: 2em; color: #222; \}
    table { border-collapse: collapse; width: 100%; \}
    th, td { border: 1px solid #ccc; padding: 0.3em 0.6em; text-align: left; \}
    .ok { color: #176f2c; \}
    .failed { color: #a4161a; font-weight: bold; \}
    pre { background: #f6f8fa; padding: 1em; overflow: auto; \}
  <if(options.theme)>
    @import url("themes/<options.theme>.css");
  <endif>
  \</style>
\</head>
\<body>
<! ---------------------------------------------------------------- header !>
\<h1><project.name> <project.version; null="(unversioned)">\</h1>
\<p>
  Build <build.number> of branch \<code><build.branch>\</code>,
  commit \<a href="<project.url>/commit/<build.commit>"><trunc(build.commit)>\</a>,
  started <build.started; format="yyyy-MM-dd HH:mm"> and ran for <build.duration>.
\</p>
<if(build.ok)>
\<p class="ok">All modules passed.\</p>
<elseif(!failures)>
\<p class="failed">The build failed before any test could run.\</p>
<else>
\<p class="failed"><length(failures)> test(s) failed.\</p>
<endif>

<! ---------------------------------------------------------------- summary !>
\<h2>Modules\</h2>
\<table>
  \<thead>
    \<tr>\<th>#\</th>\<th>Module\</th>\<th>Tests\</th>\<th>Failures\</th>\<th>Skipped\</th>\<th>Coverage\</th>\</tr>
  \</thead>
  \<tbody>
  <modules:{m |
    \<tr class="<if(m.failures)>failed<else>ok<endif>">
      \<td><i>\</td>
      \<td>\<a href="#module-<m.name>"><m.name>\</a>\</td>
      \<td><m.tests; null="0">\</td>
      \<td><m.failures; null="0">\</td>
      \<td><m.skipped; null="0">\</td>
      \<td><if(m.coverage)><m.coverage>%<else>n/a<endif>\</td>
    \</tr>
  }; separator="\n">
  \</tbody>
\</table>

<! ---------------------------------------------------------------- details !>
<modules:{m |
\<section id="module-<m.name>">
  \<h3><m.name>\</h3>
  <if(m.messages)>
  \<ul>
    <m.messages:{msg | \<li><msg>\</li>}; separator="\n">
  \</ul>
  <elseif(options.showPassed && !m.failures)>
  \<p class="ok">Nothing to report.\</p>
  <endif>
\</section>
}; separator="\n\n">

<if(failures)>
\<h2>Failures\</h2>
<failures:{f |
\<article>
  \<h4><i0>. <f.test>\</h4>
  \<p>\<code><f.file>:<f.line>\</code> <f.message; format="xml-encode">\</p>
  <if(f.trace)>
  \<pre><f.trace; separator="\n">\</pre>
  <endif>
\</article>
}>
<! only the first few are repeated in the mail that links here !>
\<h3>First failing tests\</h3>
\<ol>
  <first(failures):{f | \<li><f.test>\</li>}>
  <rest(failures):{f | \<li><f.test>\</li>}; separator="\n">
\</ol>
<endif>

<! ---------------------------------------------------------------- authors !>
<if(authors)>
\<h2>Changes by\</h2>
\<p><authors; separator=", ", null="unknown">.\</p>
\<p>Last commit: <last(authors)>\</p>
\<p>Reversed order: <reverse(authors); separator=" / "><\ ><strip(authors)>\</p>
<else>
\<p>No new commits since the previous build.\</p>
<endif>

<! ------------------------------------------------------------- history !>
<if(history)>
\<h2>Previous builds\</h2>
\<ul class="history">
  <history:{h |
    \<li class="<if(h.ok)>ok<else>failed<endif>">
      #<h.number> on <h.started; format="yyyy-MM-dd">,
      <h.duration; null="unknown duration">
    \</li>
  }; separator="\n">
\</ul>
<endif>

<! a dictionary-like lookup through a computed property name !>
\<footer>
  <project.links.(options.theme)><\n>
  Generated for <project.name> \<<project.url>><\\>
  &middot; page <[build.number, build.branch, "report"]; separator="-">
  <["index", "modules", "failures"]:{page | \<a href="<page>.html"><page>\</a>}; separator=" | ">
  <@footer>
  \<small>Contact the build team for questions about this report.\</small>
  <@end>
\</footer>
\</body>
\</html>
