// -*- mode: c++; -*-
#include "app/async_progress.hh"

#if defined(ASYNCPROG_HAVE_WX_WIDGETS)
const wxEventType wxAsyncProgressStartEvtType = wxNewEventType();
const wxEventType wxAsyncProgressEndEvtType = wxNewEventType();
const wxEventType wxAsyncProgressUpdateEvtType = wxNewEventType();
#endif