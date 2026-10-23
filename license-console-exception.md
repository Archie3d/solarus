# Solarus Console Platform Exception, version 1.0

## Additional permission under GNU GPL version 3 section 7

This Exception is an additional permission under section 7 of the GNU General Public License version 3 ("GPLv3"). It applies to the Program when the copyright holders' notice states that the Program is licensed under the GPLv3. Terms defined in the GPLv3, including "the Program", "work based on the Program", "modify", "convey", "object code", "Corresponding Source" and "Installation Information", have the same
meaning in this Exception.

## 0. Definitions

"Console Platform": a gaming platform (such as Nintendo, Sony or Microsoft consoles) whose development kit is available only under a confidentiality agreement, and on whose retail devices software runs only after the Platform Holder certifies or signs it.

"Platform Holder": the entity that controls a Console Platform.

"Platform Materials": the SDKs, system libraries, headers, tools, required middleware and documentation that a Platform Holder provides to licensed developers, and any information it designates as confidential.

"Platform Layer": code whose purpose is to let the Program run on one or more Console Platforms by sitting between the Program and the Platform Materials. It contains no part of the Program except what is needed to interface with it (for example, declarations from the Program's headers). It provides only platform services: input, audio and video output, file and save-data access, networking, threading, memory, and platform features such as accounts, achievements and storefronts.

"Console Build": an object-code form of a work based on the Program, combined with Platform Materials and optionally a Platform Layer, intended to run on a Console Platform.

## 1. Permission

You may convey a Console Build. You may license a Platform Layer under terms of your choice, including proprietary terms and terms the Platform Holder requires. For a Console Build:

a) the Platform Materials and the Platform Layer are not part of the Corresponding Source and are not subject to the GPLv3;

b) you need not provide Installation Information under GPLv3 section 6;

c) restrictions that the Platform Holder requires (technical protection measures, end-user terms, limits on installation and redistribution) are not "further restrictions" under GPLv3 section 10.

## 2. Conditions

a) This Exception releases only the Platform Materials and the Platform Layer from the GPLv3. Every other part of a Console Build (the "GPL Portion"), including any modifications you make to the Program, remains licensed under the GPLv3. You must make the Corresponding Source of the GPL Portion available as GPLv3 section 6 requires.

b) Any code that would disclose confidential Platform Materials must be placed in the Platform Layer and must not be included in the GPL Portion.

c) The Console Build's legal notices must state that it includes the Program (Solarus), licensed under the GPLv3, and say where to obtain the Corresponding Source of the GPL Portion.

d) This Exception does not apply to object code built for platforms that are not Console Platforms.

## 3. Modified versions

If you modify the Program, you may extend this Exception to your modified version, but you are not required to. If you do not, delete this Exception from your version.
