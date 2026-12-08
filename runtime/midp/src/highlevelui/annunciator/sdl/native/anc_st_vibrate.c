/*
 *   
 *
 * Copyright  1990-2007 Sun Microsystems, Inc. All Rights Reserved.
 * DO NOT ALTER OR REMOVE COPYRIGHT NOTICES OR THIS FILE HEADER
 * 
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License version
 * 2 only, as published by the Free Software Foundation.
 * 
 * This program is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License version 2 for more details (a copy is
 * included at /legal/license.txt).
 * 
 * You should have received a copy of the GNU General Public License
 * version 2 along with this work; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin St, Fifth Floor, Boston, MA
 * 02110-1301 USA
 * 
 * Please contact Sun Microsystems, Inc., 4150 Network Circle, Santa
 * Clara, CA 95054 or visit www.sun.com if you need additional
 * information or have any questions.
 */

#include <anc_vibrate.h>
#include <midp_logging.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>

EM_JS(int, web_vibrate, (int duration), {
    if (typeof navigator === 'undefined' ||
        typeof navigator.vibrate !== 'function') {
        return 0;
    }
    return duration < 0 || navigator.vibrate(duration) ? 1 : 0;
});

jboolean anc_vibration_supported(void)
{
    return web_vibrate(-1) ? KNI_TRUE : KNI_FALSE;
}
#endif

jboolean anc_start_vibrate(int duration)
{
#ifdef __EMSCRIPTEN__
    return web_vibrate(duration) ? KNI_TRUE : KNI_FALSE;
#else
    REPORT_CALL_TRACE1(LC_CORE, "LF:STUB:anc_start_vibrate(%d)\n", duration);
    (void)duration;
    return KNI_FALSE;
#endif
}

jboolean anc_stop_vibrate(void)
{
#ifdef __EMSCRIPTEN__
    return anc_start_vibrate(0);
#else
    REPORT_CALL_TRACE(LC_CORE, "LF:STUB:anc_stop_vibrate()\n");
    return KNI_FALSE;
#endif
}
