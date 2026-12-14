import android.content.Context;
import android.graphics.Typeface;
import android.text.InputFilter;
import android.text.Spanned;
import android.widget.TextView;
import java.lang.reflect.Field;
import java.lang.reflect.Method;

public final class KpadLsDateFilter implements InputFilter {
    private final TextView view;
    private final Field lineTypeField;
    private final Field calendarField;
    private final Method formatMethod;
    private Typeface targetTf;
    private boolean enableGanzhi;

    public KpadLsDateFilter(TextView view, Typeface tf, boolean enableGanzhi) {
        this.view = view;
        this.targetTf = tf;
        this.enableGanzhi = enableGanzhi;
        Field lf = null;
        Field cf = null;
        Method fm = null;
        try {
            Class<?> cls = view.getClass();
            lf = cls.getField("mCurrentLineType");
            cf = cls.getField("mCalendar");
            fm = cf.getType().getMethod("format", Context.class, CharSequence.class);
        } catch (Throwable ignored) {
        }
        this.lineTypeField = lf;
        this.calendarField = cf;
        this.formatMethod = fm;
    }

    public void updateConfig(Typeface tf, boolean enableGanzhi) {
        this.targetTf = tf;
        this.enableGanzhi = enableGanzhi;
    }

    @Override
    public CharSequence filter(CharSequence source, int start, int end,
                               Spanned dest, int dstart, int dend) {
        try {
            Typeface tf = this.targetTf;
            if (tf != null && this.view.getTypeface() != tf) {
                this.view.setTypeface(tf);
            }
            if (!this.enableGanzhi || source == null ||
                this.lineTypeField == null || this.calendarField == null || this.formatMethod == null) {
                return null;
            }
            if (this.lineTypeField.getInt(this.view) != 103) {
                return null;
            }
            Object cal = this.calendarField.get(this.view);
            Context ctx = this.view.getContext();
            if (cal == null || ctx == null) {
                return null;
            }
            String s = source.subSequence(start, end).toString();
            int sp = s.indexOf(' ');
            if (sp <= 0 || sp + 1 >= s.length()) {
                return null;
            }
            String gz = (String) this.formatMethod.invoke(cal, ctx, "YY\u5E74");
            if (gz == null || gz.isEmpty()) {
                return null;
            }
            String tail = s.substring(sp + 1);
            if (tail.startsWith(gz)) {
                return null;
            }
            return s.substring(0, sp + 1) + gz + tail;
        } catch (Throwable ignored) {
            return null;
        }
    }
}
